#pragma once

#include <memory>

#include "net/listener.h"

class TcpListener : public Listener {
  public:
    // Port 0 lets the system choose a free port: port() says which.
    explicit TcpListener(int port);
    ~TcpListener() override;

    TcpListener(const TcpListener&) = delete;
    TcpListener& operator=(const TcpListener&) = delete;

    std::unique_ptr<Connection> accept() override;
    int port() const;

  private:
    int _socket;
};
