#include "protocol/messages.h"

#include <nlohmann/json.hpp>

#include <limits>
#include <stdexcept>

namespace {

using Json = nlohmann::json;

Json parseObject(const std::string& text) {
    // The last argument asks for a "discarded" value instead of the library's own exception.
    Json object = Json::parse(text, nullptr, false);
    if (!object.is_object()) {
        throw std::runtime_error("message: not a JSON object");
    }
    return object;
}

const Json& field(const Json& object, const std::string& name) {
    if (!object.is_object() || !object.contains(name)) {
        throw std::runtime_error("message: no \"" + name + "\"");
    }
    return object.at(name);
}

std::string stringField(const Json& object, const std::string& name) {
    const Json& value = field(object, name);
    if (!value.is_string()) {
        throw std::runtime_error("message: \"" + name + "\" is not a string");
    }
    return value.get<std::string>();
}

std::string nonEmptyStringField(const Json& object, const std::string& name) {
    std::string value = stringField(object, name);
    if (value.empty()) {
        throw std::runtime_error("message: \"" + name + "\" is empty");
    }
    return value;
}

int integerField(const Json& object, const std::string& name) {
    const Json& value = field(object, name);
    if (!value.is_number_integer()) {
        throw std::runtime_error("message: \"" + name + "\" is not an integer");
    }
    // Read as a double, which holds every int exactly, so that a number too big for an int is seen
    // as such instead of wrapping round to a small one.
    double number = value.get<double>();
    if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
        throw std::runtime_error("message: \"" + name + "\" is out of range");
    }
    return value.get<int>();
}

Json parseMessage(const std::string& text, const std::string& type) {
    Json object = parseObject(text);
    if (stringField(object, "type") != type) {
        throw std::runtime_error("message: not of type \"" + type + "\"");
    }
    return object;
}

}  // namespace

HelloMessage HelloMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "hello");
    return HelloMessage{nonEmptyStringField(object, "group"), nonEmptyStringField(object, "login"),
                        integerField(object, "version")};
}

std::string HelloMessage::toJson() const {
    return Json{{"type", "hello"}, {"version", version}, {"group", group}, {"login", login}}.dump();
}

WelcomeMessage WelcomeMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "welcome");
    return WelcomeMessage{nonEmptyStringField(object, "id")};
}

std::string WelcomeMessage::toJson() const {
    return Json{{"type", "welcome"}, {"id", id}}.dump();
}

ErrorMessage ErrorMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "error");
    return ErrorMessage{nonEmptyStringField(object, "reason")};
}

std::string ErrorMessage::toJson() const {
    return Json{{"type", "error"}, {"reason", reason}}.dump();
}

SceneMessage SceneMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "scene");
    SceneMessage message{stringField(object, "scene"), {}};

    const Json& files = field(object, "files");
    if (!files.is_array()) {
        throw std::runtime_error("message: \"files\" is not an array");
    }
    for (const Json& file : files) {
        message.files.push_back(SceneFile{stringField(file, "path"), stringField(file, "bytes")});
    }
    return message;
}

std::string SceneMessage::toJson() const {
    Json fileList = Json::array();
    for (const SceneFile& file : files) {
        fileList.push_back(Json{{"path", file.path}, {"bytes", file.bytesBase64}});
    }
    return Json{{"type", "scene"}, {"scene", sceneBase64}, {"files", fileList}}.dump();
}

ReadyMessage ReadyMessage::fromJson(const std::string& text) {
    parseMessage(text, "ready");
    return ReadyMessage{};
}

std::string ReadyMessage::toJson() const { return Json{{"type", "ready"}}.dump(); }

TaskMessage TaskMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "task");
    return TaskMessage{stringField(object, "id"), integerField(object, "x"), integerField(object, "y"),
                       integerField(object, "width"), integerField(object, "height")};
}

std::string TaskMessage::toJson() const {
    return Json{{"type", "task"}, {"id", id},       {"x", x},
                {"y", y},         {"width", width}, {"height", height}}
        .dump();
}

ResultMessage ResultMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "result");
    return ResultMessage{stringField(object, "id"), integerField(object, "width"),
                         integerField(object, "height"), stringField(object, "pixels")};
}

std::string ResultMessage::toJson() const {
    return Json{{"type", "result"},
                {"id", id},
                {"width", width},
                {"height", height},
                {"pixels", pixelsBase64}}
        .dump();
}

TaskErrorMessage TaskErrorMessage::fromJson(const std::string& text) {
    Json object = parseMessage(text, "task-error");
    return TaskErrorMessage{stringField(object, "id"), nonEmptyStringField(object, "reason")};
}

std::string TaskErrorMessage::toJson() const {
    return Json{{"type", "task-error"}, {"id", id}, {"reason", reason}}.dump();
}

IdleMessage IdleMessage::fromJson(const std::string& text) {
    parseMessage(text, "idle");
    return IdleMessage{};
}

std::string IdleMessage::toJson() const { return Json{{"type", "idle"}}.dump(); }

DoneMessage DoneMessage::fromJson(const std::string& text) {
    parseMessage(text, "done");
    return DoneMessage{};
}

std::string DoneMessage::toJson() const { return Json{{"type", "done"}}.dump(); }

MessageFromController decodeFromController(const std::string& text) {
    const std::string type = stringField(parseObject(text), "type");
    if (type == "welcome") return WelcomeMessage::fromJson(text);
    if (type == "error") return ErrorMessage::fromJson(text);
    if (type == "scene") return SceneMessage::fromJson(text);
    if (type == "task") return TaskMessage::fromJson(text);
    if (type == "idle") return IdleMessage::fromJson(text);
    if (type == "done") return DoneMessage::fromJson(text);
    throw std::runtime_error("message: a controller doesn't send \"" + type + "\"");
}

MessageFromWorker decodeFromWorker(const std::string& text) {
    const std::string type = stringField(parseObject(text), "type");
    if (type == "hello") return HelloMessage::fromJson(text);
    if (type == "ready") return ReadyMessage::fromJson(text);
    if (type == "result") return ResultMessage::fromJson(text);
    if (type == "task-error") return TaskErrorMessage::fromJson(text);
    throw std::runtime_error("message: a worker doesn't send \"" + type + "\"");
}
