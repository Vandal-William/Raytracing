#include "worker/fake_connection.h"

#include <stdexcept>
#include <utility>

void FakeController::send(const std::string& json) {
    std::lock_guard<std::mutex> lock(_mutex);
    _toWorker.push_back(json);
    _changed.notify_all();
}

void FakeController::hangUp() {
    std::lock_guard<std::mutex> lock(_mutex);
    _hungUp = true;
    _changed.notify_all();
}

SentMessage FakeController::waitForMessage(std::size_t count) {
    std::unique_lock<std::mutex> lock(_mutex);
    if (!_changed.wait_for(lock, std::chrono::seconds(10), [&] { return _fromWorker.size() >= count; })) {
        throw std::runtime_error("the worker sent " + std::to_string(_fromWorker.size()) + " messages, not " +
                                 std::to_string(count));
    }
    return _fromWorker[count - 1];
}

std::vector<SentMessage> FakeController::messages() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _fromWorker;
}

bool FakeController::closedByWorker() const {
    std::lock_guard<std::mutex> lock(_mutex);
    return _closedByWorker;
}

FakeConnection::FakeConnection(std::shared_ptr<FakeController> controller)
    : _controller(std::move(controller)) {}

std::optional<std::string> FakeConnection::receiveMessage() {
    FakeController& controller = *_controller;
    std::unique_lock<std::mutex> lock(controller._mutex);
    controller._changed.wait(lock, [&] {
        return controller._closedByWorker || controller._hungUp || !controller._toWorker.empty();
    });
    if (controller._closedByWorker || controller._toWorker.empty()) {
        return std::nullopt;
    }
    std::string json = controller._toWorker.front();
    controller._toWorker.pop_front();
    return json;
}

void FakeConnection::sendMessage(const std::string& jsonBody) {
    std::lock_guard<std::mutex> lock(_controller->_mutex);
    if (_controller->_closedByWorker) {
        throw std::runtime_error("fake connection: closed");
    }
    _controller->_fromWorker.push_back(SentMessage{jsonBody, std::chrono::steady_clock::now()});
    _controller->_changed.notify_all();
}

void FakeConnection::close() {
    std::lock_guard<std::mutex> lock(_controller->_mutex);
    _controller->_closedByWorker = true;
    _controller->_changed.notify_all();
}

bool FakeConnection::isOpen() const {
    std::lock_guard<std::mutex> lock(_controller->_mutex);
    return !_controller->_closedByWorker && !_controller->_hungUp;
}
