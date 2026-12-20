#include "worker/worker.h"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <deque>
#include <exception>
#include <map>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

#include "colour/colour.h"
#include "encoding/base64.h"
#include "io/scene_loader.h"
#include "protocol/messages.h"
#include "render/trace.h"

namespace {

using Clock = std::chrono::steady_clock;

constexpr int kProtocolVersion = 1;
constexpr std::chrono::seconds kReconnectDelay(1);
constexpr std::chrono::seconds kReadyAgainDelay(1);
constexpr std::chrono::milliseconds kIdleDelay(200);

// Something the worker must react to. The meaning of text depends on the kind.
struct Event {
    enum class Kind {
        MessageReceived,   // text is the message
        ConnectionClosed,  // text is why
        RenderFinished     // text is the message to send: a result or a task-error
    };
    Kind kind;
    std::string text;
};

// Brings the events of every thread to the one that decides and sends.
class EventQueue {
  public:
    void push(Event event) {
        std::lock_guard<std::mutex> lock(_mutex);
        _events.push_back(std::move(event));
        _changed.notify_one();
    }

    Event pop() {
        std::unique_lock<std::mutex> lock(_mutex);
        _changed.wait(lock, [&] { return !_events.empty(); });
        return takeFirst();
    }

    // std::nullopt if nothing has happened by then.
    std::optional<Event> popUntil(Clock::time_point deadline) {
        std::unique_lock<std::mutex> lock(_mutex);
        if (!_changed.wait_until(lock, deadline, [&] { return !_events.empty(); })) {
            return std::nullopt;
        }
        return takeFirst();
    }

  private:
    Event takeFirst() {
        Event event = std::move(_events.front());
        _events.pop_front();
        return event;
    }

    std::mutex _mutex;
    std::condition_variable _changed;
    std::deque<Event> _events;
};

// Passes on every message, until the connection closes or breaks.
void receiveMessages(Connection& connection, EventQueue& events) {
    try {
        while (std::optional<std::string> message = connection.receiveMessage()) {
            events.push(Event{Event::Kind::MessageReceived, std::move(*message)});
        }
        events.push(Event{Event::Kind::ConnectionClosed, "the connection is closed"});
    } catch (const std::exception& error) {
        events.push(Event{Event::Kind::ConnectionClosed, error.what()});
    }
}

LoadedScene loadReceivedScene(const SceneMessage& message) {
    std::map<std::string, std::vector<std::byte>> models;
    for (const SceneFile& file : message.files) {
        models[file.path] = base64Decode(file.bytesBase64);
    }

    std::vector<std::byte> bytes = base64Decode(message.sceneBase64);
    std::string json(reinterpret_cast<const char*>(bytes.data()), bytes.size());
    return loadSceneFromJson(json, models);
}

// Written without x + width, which could be too big for an int.
bool isInsideImage(const TaskMessage& task, const LoadedScene& loaded) {
    return task.x >= 0 && task.y >= 0 && task.width >= 1 && task.height >= 1 &&
           task.width <= loaded.imageWidth && task.height <= loaded.imageHeight &&
           task.x <= loaded.imageWidth - task.width && task.y <= loaded.imageHeight - task.height;
}

// Columns, rows and sizes given to the camera are those of the whole image (RFC part 02, 2.5).
std::vector<std::byte> renderPixels(const TaskMessage& task, const LoadedScene& loaded) {
    std::vector<std::byte> pixels;
    for (int row = task.y; row < task.y + task.height; ++row) {
        for (int column = task.x; column < task.x + task.width; ++column) {
            Ray ray = loaded.camera.rayThroughPixel(column, row, loaded.imageWidth, loaded.imageHeight);
            Colour colour = trace(ray, loaded.scene);
            pixels.push_back(static_cast<std::byte>(colourToByte(colour.r())));
            pixels.push_back(static_cast<std::byte>(colourToByte(colour.g())));
            pixels.push_back(static_cast<std::byte>(colourToByte(colour.b())));
        }
    }
    return pixels;
}

void renderTask(const TaskMessage& task, const LoadedScene& loaded, EventQueue& events) {
    std::string answer;
    try {
        std::string pixels = base64Encode(renderPixels(task, loaded));
        answer = ResultMessage{task.id, task.width, task.height, pixels}.toJson();
    } catch (const std::exception& error) {
        answer = TaskErrorMessage{task.id, std::string("cannot render: ") + error.what()}.toJson();
    }
    events.push(Event{Event::Kind::RenderFinished, answer});
}

// Asks for tasks and renders them, for one scene, until an exception ends the connection.
// Tasks are rendered in a thread of their own, so that a message received meanwhile is answered.
class TaskLoop {
  public:
    TaskLoop(Connection& connection, EventQueue& events, const LoadedScene& loaded)
        : _connection(connection), _events(events), _loaded(loaded) {}

    ~TaskLoop() {
        if (_renderer.joinable()) {
            _renderer.join();
        }
    }

    void run() {
        askForTask();
        while (true) {
            std::optional<Event> event = _askAgainAt ? _events.popUntil(*_askAgainAt) : _events.pop();
            if (!event) {
                askForTask();
            } else if (event->kind == Event::Kind::ConnectionClosed) {
                throw std::runtime_error(event->text);
            } else if (event->kind == Event::Kind::RenderFinished) {
                finishTask(event->text);
            } else {
                react(decodeFromController(event->text));
            }
        }
    }

  private:
    void askForTask() {
        _connection.sendMessage(ReadyMessage().toJson());
        _askAgainAt = Clock::now() + kReadyAgainDelay;
    }

    void react(const MessageFromController& message) {
        if (const TaskMessage* task = std::get_if<TaskMessage>(&message)) {
            startTask(*task);
        } else if (std::holds_alternative<IdleMessage>(message)) {
            // During a task, this can only answer a "ready" sent before it.
            if (!rendering() && !_done) {
                _askAgainAt = Clock::now() + kIdleDelay;
            }
        } else if (std::holds_alternative<DoneMessage>(message)) {
            _done = true;
            _askAgainAt.reset();
        } else if (const ErrorMessage* error = std::get_if<ErrorMessage>(&message)) {
            throw std::runtime_error("error from the controller: " + error->reason);
        } else {
            throw std::runtime_error("the controller sent welcome or scene twice");
        }
    }

    void startTask(const TaskMessage& task) {
        if (_done) {
            return;
        }
        if (rendering()) {
            _connection.sendMessage(TaskErrorMessage{task.id, "busy"}.toJson());
            return;
        }
        if (!isInsideImage(task, _loaded)) {
            _connection.sendMessage(TaskErrorMessage{task.id, "not inside the image"}.toJson());
            askForTask();
            return;
        }
        _askAgainAt.reset();
        _renderer = std::thread([this, task] { renderTask(task, _loaded, _events); });
    }

    void finishTask(const std::string& answer) {
        _renderer.join();
        if (!_done) {
            _connection.sendMessage(answer);
            askForTask();
        }
    }

    // From the start of a task until finishTask, which joins the thread.
    bool rendering() const { return _renderer.joinable(); }

    Connection& _connection;
    EventQueue& _events;
    const LoadedScene& _loaded;
    std::thread _renderer;
    std::optional<Clock::time_point> _askAgainAt;  // empty when there is nothing to ask for
    bool _done = false;
};

// Waits, for as long as it takes, for the one message that can come next.
template <typename Expected>
Expected waitFor(EventQueue& events, const std::string& name) {
    Event event = events.pop();
    if (event.kind == Event::Kind::ConnectionClosed) {
        throw std::runtime_error(event.text);
    }

    MessageFromController message = decodeFromController(event.text);
    if (const ErrorMessage* error = std::get_if<ErrorMessage>(&message)) {
        throw std::runtime_error("error from the controller: " + error->reason);
    }
    if (const Expected* expected = std::get_if<Expected>(&message)) {
        return *expected;
    }
    throw std::runtime_error("the controller sent something else than " + name);
}

}  // namespace

Worker::Worker(const std::string& group, const std::string& login, Connect connect, std::ostream& log)
    : _group(group), _login(login), _connect(std::move(connect)), _log(log) {}

void Worker::run() {
    while (true) {
        try {
            std::unique_ptr<Connection> connection = _connect();
            serve(*connection);
        } catch (const std::exception& error) {
            _log << "worker: " << error.what() << std::endl;
        }
        std::this_thread::sleep_for(kReconnectDelay);
    }
}

void Worker::serve(Connection& connection) {
    EventQueue events;
    std::thread receiver([&] { receiveMessages(connection, events); });

    try {
        connection.sendMessage(HelloMessage{_group, _login, kProtocolVersion}.toJson());
        _log << "worker: connected, waiting for a controller" << std::endl;

        WelcomeMessage welcome = waitFor<WelcomeMessage>(events, "welcome");
        _log << "worker: welcomed as " << welcome.id << std::endl;

        LoadedScene loaded = loadReceivedScene(waitFor<SceneMessage>(events, "scene"));
        _log << "worker: scene received, " << loaded.imageWidth << "x" << loaded.imageHeight << std::endl;

        TaskLoop(connection, events, loaded).run();
    } catch (const std::exception& error) {
        _log << "worker: " << error.what() << std::endl;
    }

    // Also wakes up the receiver, if it still waits for a message.
    connection.close();
    receiver.join();
}
