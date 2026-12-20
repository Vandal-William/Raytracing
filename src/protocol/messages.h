#pragma once

#include <string>
#include <variant>
#include <vector>

// One type per message of the RFC, parts 03 and 04.
//
// fromJson throws std::runtime_error if the text is not that message: not a JSON object, another
// "type", a field missing, of the wrong type, or empty where the RFC wants a non-empty string.
// The receiver must then close the connection (part 03, rules 2 and 8). Fields the RFC doesn't
// define are ignored. toJson gives the text to pass to Connection::sendMessage.

// Worker to controller, as soon as the connection opens. Any version is decoded: the controller
// answers "error" to one it doesn't speak.
struct HelloMessage {
    std::string group;
    std::string login;
    int version;

    static HelloMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Controller to worker: the hello is accepted. The id is unique to the connection.
struct WelcomeMessage {
    std::string id;

    static WelcomeMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Controller to worker: the hello is refused, and the connection closes.
struct ErrorMessage {
    std::string reason;

    static ErrorMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// One OBJ file of the scene. The path is exactly the mesh's "obj" string.
struct SceneFile {
    std::string path;
    std::string bytesBase64;
};

// Controller to worker, once per connection: the scene file, and the models it names.
struct SceneMessage {
    std::string sceneBase64;
    std::vector<SceneFile> files;

    static SceneMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Worker to controller: give me a task.
struct ReadyMessage {
    static ReadyMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Controller to worker: render this rectangle of the image. x and y are its top-left pixel.
struct TaskMessage {
    std::string id;
    int x;
    int y;
    int width;
    int height;

    static TaskMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Worker to controller: the pixels of a task, 3 bytes each, row by row from the top.
struct ResultMessage {
    std::string id;
    int width;
    int height;
    std::string pixelsBase64;

    static ResultMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Worker to controller: this task is not rendered, but the connection stays open.
struct TaskErrorMessage {
    std::string id;
    std::string reason;

    static TaskErrorMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Controller to worker: nothing to give yet, ask again in 200 ms.
struct IdleMessage {
    static IdleMessage fromJson(const std::string& text);
    std::string toJson() const;
};

// Controller to worker: this render is finished.
struct DoneMessage {
    static DoneMessage fromJson(const std::string& text);
    std::string toJson() const;
};

using MessageFromController = std::variant<WelcomeMessage, ErrorMessage, SceneMessage, TaskMessage,
                                           IdleMessage, DoneMessage>;
using MessageFromWorker =
    std::variant<HelloMessage, ReadyMessage, ResultMessage, TaskErrorMessage>;

// Reads "type", then decodes that message. Both throw std::runtime_error, as fromJson does, also
// for a type that is unknown or that only the other side may send.
MessageFromController decodeFromController(const std::string& text);
MessageFromWorker decodeFromWorker(const std::string& text);
