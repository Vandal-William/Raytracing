#pragma once

#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <vector>

#include "net/connection.h"

struct SentMessage {
    std::string json;
    std::chrono::steady_clock::time_point time;
};

// The controller's end of a FakeConnection. It outlives the connection, so a test can still look at
// what the worker sent once the worker has dropped it.
class FakeController {
  public:
    // Gives the worker a message to receive, after those already given.
    void send(const std::string& json);

    // Closes the connection, once the worker has received the messages given before.
    void hangUp();

    // Waits until the worker has sent count messages in all, and returns the last of them.
    // Fails the test if that takes more than 10 seconds.
    SentMessage waitForMessage(std::size_t count);

    std::vector<SentMessage> messages() const;

    // True once the worker has closed its end.
    bool closedByWorker() const;

  private:
    friend class FakeConnection;

    mutable std::mutex _mutex;
    std::condition_variable _changed;
    std::deque<std::string> _toWorker;
    std::vector<SentMessage> _fromWorker;
    bool _hungUp = false;
    bool _closedByWorker = false;
};

// A Connection in memory, with no socket.
class FakeConnection : public Connection {
  public:
    explicit FakeConnection(std::shared_ptr<FakeController> controller);

    std::optional<std::string> receiveMessage() override;
    void sendMessage(const std::string& jsonBody) override;
    void close() override;
    bool isOpen() const override;

  private:
    std::shared_ptr<FakeController> _controller;
};
