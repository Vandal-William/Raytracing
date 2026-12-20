#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <future>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "encoding/base64.h"
#include "protocol/messages.h"
#include "test_helpers.h"
#include "worker/fake_connection.h"
#include "worker/worker.h"

using namespace std::chrono_literals;
using Clock = std::chrono::steady_clock;

namespace {

// Runs Worker::serve in the background, on a connection whose other end is the test.
class ServedConnection {
  public:
    ServedConnection() : controller(std::make_shared<FakeController>()) {
        _ended = std::async(std::launch::async, [this] {
            FakeConnection connection(controller);
            Worker worker("rayban", "alice", nullptr, _log);
            worker.serve(connection);
        });
    }

    ~ServedConnection() { controller->hangUp(); }

    bool endsWithin(std::chrono::milliseconds delay) { return _ended.wait_for(delay) == std::future_status::ready; }

    // Only once the connection has ended: until then the worker may still write to it.
    std::string log() {
        _ended.wait();
        return _log.str();
    }

    std::shared_ptr<FakeController> controller;

  private:
    std::ostringstream _log;
    std::future<void> _ended;
};

std::string sceneMessage(const std::string& sceneJson, const std::vector<SceneFile>& files = {}) {
    return SceneMessage{base64Encode(bytesOf(sceneJson)), files}.toJson();
}

std::string scene(int width, int height, const std::string& objects) {
    return R"({"image": {"width": )" + std::to_string(width) + R"(, "height": )" + std::to_string(height) + R"(},
        "camera": {"eye": {"x":0,"y":0,"z":-1}, "screenCentre": {"x":0,"y":0,"z":0}, "screenWidth": 1},
        "reflections": 0, "ambient": 0, "background": {"r": 0.5, "g": 0.25, "b": 0.75},
        "sun": {"direction": {"x": -1, "y": -1, "z": 0}}, "objects": [)" + objects + "]}";
}

// The "flat" scene of RFC part 07: every pixel is (0.5, 0.25, 0.75) * 255 = (127.5, 63.75, 191.25),
// truncated to (127, 63, 191).
const std::string flatScene = scene(320, 180, "");
const std::string sky = "\x7f\x3f\xbf";

const std::string welcome = WelcomeMessage{"7"}.toJson();

std::string typeOf(const SentMessage& message) {
    MessageFromWorker decoded = decodeFromWorker(message.json);
    if (std::holds_alternative<HelloMessage>(decoded)) return "hello";
    if (std::holds_alternative<ReadyMessage>(decoded)) return "ready";
    if (std::holds_alternative<ResultMessage>(decoded)) return "result";
    return "task-error";
}

// Goes through hello, welcome and scene, up to the first ready: message number 2.
void startRender(FakeController& controller, const std::string& sceneJson) {
    controller.send(welcome);
    controller.send(sceneMessage(sceneJson));
    REQUIRE(typeOf(controller.waitForMessage(2)) == "ready");
}

}  // namespace

TEST_CASE("the worker says hello first, without waiting for the controller", "[worker]") {
    ServedConnection served;

    HelloMessage hello = HelloMessage::fromJson(served.controller->waitForMessage(1).json);

    REQUIRE(hello.group == "rayban");
    REQUIRE(hello.login == "alice");
    REQUIRE(hello.version == 1);
}

TEST_CASE("the worker keeps waiting for welcome, and sends nothing meanwhile", "[worker]") {
    ServedConnection served;

    REQUIRE_FALSE(served.endsWithin(1500ms));
    REQUIRE(served.controller->messages().size() == 1);
}

TEST_CASE("the worker asks for work only once it has the scene", "[worker]") {
    ServedConnection served;
    served.controller->send(welcome);
    std::this_thread::sleep_for(100ms);
    REQUIRE(served.controller->messages().size() == 1);

    served.controller->send(sceneMessage(flatScene));

    REQUIRE(typeOf(served.controller->waitForMessage(2)) == "ready");
}

TEST_CASE("the worker sends back the pixels of its task, then asks for another", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, flatScene);

    served.controller->send(TaskMessage{"t-1", 64, 128, 2, 1}.toJson());

    ResultMessage result = ResultMessage::fromJson(served.controller->waitForMessage(3).json);
    REQUIRE(result.id == "t-1");
    REQUIRE(result.width == 2);
    REQUIRE(result.height == 1);
    REQUIRE(base64Decode(result.pixelsBase64) == bytesOf(sky + sky));
    REQUIRE(typeOf(served.controller->waitForMessage(4)) == "ready");
}

// A 2 by 2 image of a wall on the left, at x = -100 and facing right, in front of the sky. The rays
// of column 0 go left and reach the wall, those of column 1 go right and see the sky.
// The sun comes from (1, 1, 0) / sqrt(2), so the wall has brightness 1 / sqrt(2) = 0.7071, and its
// colour (1, 0, 0) gives 0.7071 * 255 = 180.3: the byte 180 = 0xb4.
static const std::string wallScene = scene(2, 2, R"({"type": "plane", "position": {"x":-100,"y":0,"z":0},
    "normal": {"x":1,"y":0,"z":0}, "material": {"colour": {"r":1,"g":0,"b":0}, "reflectivity": 0}})");
static const std::string wall = std::string("\xb4\x00\x00", 3);

TEST_CASE("pixels go from left to right, row after row", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, wallScene);

    served.controller->send(TaskMessage{"t-1", 0, 0, 2, 2}.toJson());

    ResultMessage result = ResultMessage::fromJson(served.controller->waitForMessage(3).json);
    REQUIRE(base64Decode(result.pixelsBase64) == bytesOf(wall + sky + wall + sky));
}

// A worker that counted from the corner of the tile, or used its size, would see the middle of the
// wall or the same pixel twice.
TEST_CASE("a task's pixels are placed in the whole image", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, wallScene);

    served.controller->send(TaskMessage{"left", 0, 0, 1, 2}.toJson());
    ResultMessage left = ResultMessage::fromJson(served.controller->waitForMessage(3).json);
    served.controller->waitForMessage(4);
    served.controller->send(TaskMessage{"right", 1, 0, 1, 2}.toJson());
    ResultMessage right = ResultMessage::fromJson(served.controller->waitForMessage(5).json);

    REQUIRE(base64Decode(left.pixelsBase64) == bytesOf(wall + wall));
    REQUIRE(base64Decode(right.pixelsBase64) == bytesOf(sky + sky));
}

// Both tasks wait in line before the first pixel is rendered, and the first is large, so the second
// is read long before the first is finished.
TEST_CASE("a task that arrives during another is refused as busy", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, scene(2000, 2000, ""));

    served.controller->send(TaskMessage{"first", 0, 0, 2000, 2000}.toJson());
    served.controller->send(TaskMessage{"second", 0, 0, 1, 1}.toJson());

    TaskErrorMessage busy = TaskErrorMessage::fromJson(served.controller->waitForMessage(3).json);
    REQUIRE(busy.id == "second");
    REQUIRE(busy.reason == "busy");
    REQUIRE(ResultMessage::fromJson(served.controller->waitForMessage(4).json).id == "first");
    REQUIRE(typeOf(served.controller->waitForMessage(5)) == "ready");
}

TEST_CASE("a task outside the image is refused, and the worker asks for another", "[worker]") {
    const std::vector<TaskMessage> tasks = {{"t", 320, 0, 1, 1},  {"t", 0, 180, 1, 1}, {"t", -1, 0, 1, 1},
                                            {"t", 0, -1, 1, 1},   {"t", 0, 0, 0, 1},   {"t", 0, 0, 1, -1},
                                            {"t", 300, 0, 21, 1}, {"t", 1, 0, 2147483647, 1}};
    ServedConnection served;
    startRender(*served.controller, flatScene);

    std::size_t count = 2;
    for (const TaskMessage& task : tasks) {
        INFO(task.toJson());
        served.controller->send(task.toJson());
        REQUIRE(typeOf(served.controller->waitForMessage(count + 1)) == "task-error");
        REQUIRE(typeOf(served.controller->waitForMessage(count + 2)) == "ready");
        count += 2;
    }
}

TEST_CASE("a ready without an answer is sent again after 1 second", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, flatScene);

    SentMessage first = served.controller->waitForMessage(2);
    SentMessage second = served.controller->waitForMessage(3);
    SentMessage third = served.controller->waitForMessage(4);

    REQUIRE(typeOf(second) == "ready");
    REQUIRE(typeOf(third) == "ready");
    REQUIRE(second.time - first.time >= 1000ms);
    REQUIRE(second.time - first.time < 1500ms);
    REQUIRE(third.time - second.time >= 1000ms);
}

TEST_CASE("after idle the worker asks again in 200 ms", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, flatScene);

    Clock::time_point idleAt = Clock::now();
    served.controller->send(IdleMessage().toJson());
    SentMessage next = served.controller->waitForMessage(3);

    REQUIRE(typeOf(next) == "ready");
    REQUIRE(next.time - idleAt >= 200ms);
    REQUIRE(next.time - idleAt < 700ms);
}

TEST_CASE("after done the worker asks for nothing, and waits for the controller to close", "[worker]") {
    ServedConnection served;
    startRender(*served.controller, flatScene);

    served.controller->send(DoneMessage().toJson());

    REQUIRE_FALSE(served.endsWithin(1500ms));
    REQUIRE(served.controller->messages().size() == 2);
    served.controller->hangUp();
    REQUIRE(served.endsWithin(5s));
}

TEST_CASE("a scene the worker can't use closes the connection, without asking for work", "[worker]") {
    const std::string mesh = scene(4, 3, R"({"type": "mesh", "obj": "a.obj", "position": {"x":0,"y":0,"z":5},
        "material": {"colour": {"r":1,"g":0,"b":0}, "reflectivity": 0}})");
    const std::vector<std::string> badScenes = {
        SceneMessage{"not base64", {}}.toJson(),
        sceneMessage("not JSON"),
        sceneMessage("{}"),
        sceneMessage(mesh),
        sceneMessage(mesh, {{"a.obj", "not base64"}}),
        sceneMessage(mesh, {{"a.obj", base64Encode(bytesOf("f 1 2 3\n"))}}),
    };

    for (const std::string& badScene : badScenes) {
        INFO(badScene);
        ServedConnection served;
        served.controller->send(welcome);
        served.controller->send(badScene);

        REQUIRE(served.endsWithin(5s));
        REQUIRE(served.controller->closedByWorker());
        REQUIRE(served.controller->messages().size() == 1);
    }
}

TEST_CASE("a message that is unknown, or comes at the wrong time, closes the connection", "[worker]") {
    const std::string task = TaskMessage{"t", 0, 0, 1, 1}.toJson();
    const std::vector<std::vector<std::string>> conversations = {
        {R"({"type": "teapot"})"},
        {R"({"type": "welcome"})"},
        {sceneMessage(flatScene)},
        {welcome, task},
        {welcome, welcome},
        {welcome, sceneMessage(flatScene), sceneMessage(flatScene)},
        {welcome, sceneMessage(flatScene), R"({"type": "ready"})"},
    };

    for (const std::vector<std::string>& conversation : conversations) {
        INFO(conversation.back());
        ServedConnection served;
        for (const std::string& message : conversation) {
            served.controller->send(message);
        }

        REQUIRE(served.endsWithin(5s));
        REQUIRE(served.controller->closedByWorker());
    }
}

TEST_CASE("an error from the controller ends the connection, and its reason is logged", "[worker]") {
    ServedConnection served;

    served.controller->send(ErrorMessage{"unsupported version 1"}.toJson());

    REQUIRE(served.endsWithin(5s));
    REQUIRE(served.log().find("unsupported version 1") != std::string::npos);
}

// Not a std::exception, so run() lets it through: the only way out of a loop that never ends.
struct StopRun {};

TEST_CASE("the worker connects again after each failure, at least 1 second later", "[worker]") {
    auto first = std::make_shared<FakeController>();
    first->send(welcome);
    first->send(sceneMessage(flatScene));
    auto second = std::make_shared<FakeController>();
    second->send(welcome);

    std::vector<Clock::time_point> attempts;
    auto connect = [&]() -> std::unique_ptr<Connection> {
        attempts.push_back(Clock::now());
        switch (attempts.size()) {
            case 1:
                throw std::runtime_error("nobody there");
            case 2:
                return std::make_unique<FakeConnection>(first);
            case 3:
                return std::make_unique<FakeConnection>(second);
            default:
                throw StopRun{};
        }
    };
    std::ostringstream log;
    Worker worker("rayban", "alice", connect, log);
    std::future<void> running = std::async(std::launch::async, [&] { worker.run(); });

    // The first connection gets as far as asking for work.
    first->waitForMessage(2);
    Clock::time_point firstClosed = Clock::now();
    first->hangUp();

    // The second starts over with hello. The old scene is forgotten: no ready without a new one.
    REQUIRE(typeOf(second->waitForMessage(1)) == "hello");
    std::this_thread::sleep_for(100ms);
    REQUIRE(second->messages().size() == 1);
    second->hangUp();

    REQUIRE_THROWS_AS(running.get(), StopRun);
    REQUIRE(attempts.size() == 4);
    REQUIRE(attempts[1] - attempts[0] >= 1s);
    REQUIRE(attempts[2] - firstClosed >= 1s);
    REQUIRE(attempts[3] - attempts[2] >= 1s);
}
