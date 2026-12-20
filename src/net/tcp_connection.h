#pragma once

#include <atomic>
#include <cstddef>
#include <optional>
#include <string>

#include "net/connection.h"

class TcpConnection : public Connection {
  public:
    // Takes over a connected socket, and closes it at the end.
    explicit TcpConnection(int socket);
    ~TcpConnection() override;

    TcpConnection(const TcpConnection&) = delete;
    TcpConnection& operator=(const TcpConnection&) = delete;

    std::optional<std::string> receiveMessage() override;
    void sendMessage(const std::string& jsonBody) override;
    void close() override;
    bool isOpen() const override;

  private:
    // Reads until it has size bytes or the stream ends, and returns how many it read.
    std::size_t readBytes(char* bytes, std::size_t size);

    int _socket;
    std::atomic<bool> _open;
};
