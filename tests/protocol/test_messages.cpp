#include <catch2/catch_test_macros.hpp>

#include <nlohmann/json.hpp>

#include <stdexcept>
#include <string>
#include <variant>

#include "protocol/messages.h"

using Json = nlohmann::json;

// The texts below are the examples of RFC parts 03 and 04. JSON objects have no order, so what
// we write is compared as JSON, not as text.

TEST_CASE("hello is written and read as in the RFC", "[messages]") {
    const std::string text = R"({"type": "hello", "version": 1, "group": "rayban", "login": "alice"})";

    HelloMessage hello = HelloMessage::fromJson(text);

    REQUIRE(hello.group == "rayban");
    REQUIRE(hello.login == "alice");
    REQUIRE(hello.version == 1);
    REQUIRE(Json::parse(hello.toJson()) == Json::parse(text));
}

TEST_CASE("a hello of another version is still read, so the controller can refuse it", "[messages]") {
    HelloMessage hello = HelloMessage::fromJson(
        R"({"type": "hello", "version": 2, "group": "rayban", "login": "alice"})");

    REQUIRE(hello.version == 2);
}

TEST_CASE("welcome is written and read as in the RFC", "[messages]") {
    const std::string text = R"({"type": "welcome", "id": "7"})";

    WelcomeMessage welcome = WelcomeMessage::fromJson(text);

    REQUIRE(welcome.id == "7");
    REQUIRE(Json::parse(welcome.toJson()) == Json::parse(text));
}

TEST_CASE("error is written and read as in the RFC", "[messages]") {
    const std::string text = R"({"type": "error", "reason": "unsupported version 2"})";

    ErrorMessage error = ErrorMessage::fromJson(text);

    REQUIRE(error.reason == "unsupported version 2");
    REQUIRE(Json::parse(error.toJson()) == Json::parse(text));
}

TEST_CASE("scene is written and read as in the RFC", "[messages]") {
    const std::string text = R"({"type": "scene", "scene": "e30=",
        "files": [{"path": "models/monkey.obj", "bytes": "Zg=="}, {"path": "models/cube.obj", "bytes": ""}]})";

    SceneMessage scene = SceneMessage::fromJson(text);

    REQUIRE(scene.sceneBase64 == "e30=");
    REQUIRE(scene.files.size() == 2);
    REQUIRE(scene.files[0].path == "models/monkey.obj");
    REQUIRE(scene.files[0].bytesBase64 == "Zg==");
    REQUIRE(scene.files[1].path == "models/cube.obj");
    REQUIRE(Json::parse(scene.toJson()) == Json::parse(text));
}

TEST_CASE("a scene without models still has a list of files", "[messages]") {
    SceneMessage scene{"e30=", {}};

    REQUIRE(Json::parse(scene.toJson()) == Json::parse(R"({"type": "scene", "scene": "e30=", "files": []})"));
}

TEST_CASE("task is written and read as in the RFC", "[messages]") {
    const std::string text =
        R"({"type": "task", "id": "t-0042", "x": 1280, "y": 0, "width": 64, "height": 32})";

    TaskMessage task = TaskMessage::fromJson(text);

    REQUIRE(task.id == "t-0042");
    REQUIRE(task.x == 1280);
    REQUIRE(task.y == 0);
    REQUIRE(task.width == 64);
    REQUIRE(task.height == 32);
    REQUIRE(Json::parse(task.toJson()) == Json::parse(text));
}

TEST_CASE("result is written and read as in the RFC", "[messages]") {
    const std::string text =
        R"({"type": "result", "id": "t-0042", "width": 1, "height": 2, "pixels": "AAAAAAAA"})";

    ResultMessage result = ResultMessage::fromJson(text);

    REQUIRE(result.id == "t-0042");
    REQUIRE(result.width == 1);
    REQUIRE(result.height == 2);
    REQUIRE(result.pixelsBase64 == "AAAAAAAA");
    REQUIRE(Json::parse(result.toJson()) == Json::parse(text));
}

TEST_CASE("task-error is written and read as in the RFC", "[messages]") {
    const std::string text = R"({"type": "task-error", "id": "t-0001", "reason": "busy"})";

    TaskErrorMessage error = TaskErrorMessage::fromJson(text);

    REQUIRE(error.id == "t-0001");
    REQUIRE(error.reason == "busy");
    REQUIRE(Json::parse(error.toJson()) == Json::parse(text));
}

TEST_CASE("ready, idle and done hold nothing but their type", "[messages]") {
    REQUIRE(Json::parse(ReadyMessage().toJson()) == Json::parse(R"({"type": "ready"})"));
    REQUIRE(Json::parse(IdleMessage().toJson()) == Json::parse(R"({"type": "idle"})"));
    REQUIRE(Json::parse(DoneMessage().toJson()) == Json::parse(R"({"type": "done"})"));
    REQUIRE_NOTHROW(ReadyMessage::fromJson(R"({"type": "ready"})"));
    REQUIRE_NOTHROW(IdleMessage::fromJson(R"({"type": "idle"})"));
    REQUIRE_NOTHROW(DoneMessage::fromJson(R"({"type": "done"})"));
}

TEST_CASE("a field the RFC doesn't define is ignored", "[messages]") {
    REQUIRE(WelcomeMessage::fromJson(R"({"type": "welcome", "id": "7", "motd": "hi"})").id == "7");
}

TEST_CASE("a message with a field missing, of the wrong type or empty is refused", "[messages]") {
    REQUIRE_THROWS_AS(HelloMessage::fromJson(R"({"type":"hello","version":1,"group":"rayban"})"), std::runtime_error);
    REQUIRE_THROWS_AS(HelloMessage::fromJson(R"({"type":"hello","version":1,"group":"","login":"a"})"), std::runtime_error);
    REQUIRE_THROWS_AS(HelloMessage::fromJson(R"({"type":"hello","version":1,"group":"g","login":""})"), std::runtime_error);
    REQUIRE_THROWS_AS(HelloMessage::fromJson(R"({"type":"hello","version":"1","group":"g","login":"a"})"), std::runtime_error);
    REQUIRE_THROWS_AS(WelcomeMessage::fromJson(R"({"type":"welcome","id":7})"), std::runtime_error);
    REQUIRE_THROWS_AS(WelcomeMessage::fromJson(R"({"type":"welcome","id":""})"), std::runtime_error);
    REQUIRE_THROWS_AS(ErrorMessage::fromJson(R"({"type":"error","reason":""})"), std::runtime_error);
    REQUIRE_THROWS_AS(SceneMessage::fromJson(R"({"type":"scene","scene":"e30="})"), std::runtime_error);
    REQUIRE_THROWS_AS(SceneMessage::fromJson(R"({"type":"scene","scene":{},"files":[]})"), std::runtime_error);
    REQUIRE_THROWS_AS(SceneMessage::fromJson(R"({"type":"scene","scene":"e30=","files":{}})"), std::runtime_error);
    REQUIRE_THROWS_AS(SceneMessage::fromJson(R"({"type":"scene","scene":"e30=","files":["a.obj"]})"), std::runtime_error);
    REQUIRE_THROWS_AS(SceneMessage::fromJson(R"({"type":"scene","scene":"e30=","files":[{"path":"a.obj"}]})"), std::runtime_error);
    REQUIRE_THROWS_AS(TaskMessage::fromJson(R"({"type":"task","id":"t","x":0,"y":0,"width":64})"), std::runtime_error);
    REQUIRE_THROWS_AS(ResultMessage::fromJson(R"({"type":"result","id":"t","width":1,"height":1})"), std::runtime_error);
    REQUIRE_THROWS_AS(TaskErrorMessage::fromJson(R"({"type":"task-error","id":"t","reason":""})"), std::runtime_error);
}

TEST_CASE("a number that is not whole, or does not fit in an int, is refused", "[messages]") {
    for (const char* x : {"0.5", "2147483648", "-2147483649", "18446744073709551615"}) {
        INFO(x);
        std::string text = std::string(R"({"type":"task","id":"t","y":0,"width":1,"height":1,"x":)") + x + "}";
        REQUIRE_THROWS_AS(TaskMessage::fromJson(text), std::runtime_error);
    }
}

TEST_CASE("fromJson refuses a message of another type", "[messages]") {
    REQUIRE_THROWS_AS(IdleMessage::fromJson(R"({"type": "done"})"), std::runtime_error);
}

TEST_CASE("a message is decoded by its type", "[messages]") {
    MessageFromController task = decodeFromController(
        R"({"type": "task", "id": "t-0042", "x": 1280, "y": 0, "width": 64, "height": 64})");
    REQUIRE(std::get<TaskMessage>(task).id == "t-0042");

    REQUIRE(std::holds_alternative<WelcomeMessage>(decodeFromController(R"({"type":"welcome","id":"7"})")));
    REQUIRE(std::holds_alternative<ErrorMessage>(decodeFromController(R"({"type":"error","reason":"r"})")));
    REQUIRE(std::holds_alternative<SceneMessage>(decodeFromController(R"({"type":"scene","scene":"","files":[]})")));
    REQUIRE(std::holds_alternative<IdleMessage>(decodeFromController(R"({"type":"idle"})")));
    REQUIRE(std::holds_alternative<DoneMessage>(decodeFromController(R"({"type":"done"})")));

    REQUIRE(std::holds_alternative<HelloMessage>(
        decodeFromWorker(R"({"type":"hello","version":1,"group":"g","login":"l"})")));
    REQUIRE(std::holds_alternative<ReadyMessage>(decodeFromWorker(R"({"type":"ready"})")));
    REQUIRE(std::holds_alternative<ResultMessage>(
        decodeFromWorker(R"({"type":"result","id":"t","width":1,"height":1,"pixels":"AAAA"})")));
    REQUIRE(std::holds_alternative<TaskErrorMessage>(
        decodeFromWorker(R"({"type":"task-error","id":"t","reason":"busy"})")));
}

TEST_CASE("bytes that are not a message of the other side are refused", "[messages]") {
    for (const char* text : {"", "hello", "[]", "\"idle\"", "{}", R"({"type": 4})", R"({"type": "teapot"})",
                             R"({"type": "idle"} {)"}) {
        INFO(text);
        REQUIRE_THROWS_AS(decodeFromController(text), std::runtime_error);
        REQUIRE_THROWS_AS(decodeFromWorker(text), std::runtime_error);
    }
    REQUIRE_THROWS_AS(decodeFromController(R"({"type": "ready"})"), std::runtime_error);
    REQUIRE_THROWS_AS(decodeFromWorker(R"({"type": "idle"})"), std::runtime_error);
}
