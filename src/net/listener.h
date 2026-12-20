#pragma once

#include <memory>
#include <string>

#include "net/connection.h"

class Listener {
  public:
    virtual ~Listener() = default;

    // Waits for a client to connect, and returns the connection to it.
    virtual std::unique_ptr<Connection> accept() = 0;
};

// Listens for TCP connections on every address of the machine.
// Throws std::runtime_error if it can't, for example if the port is taken.
std::unique_ptr<Listener> makeTcpListener(int port);

// Connects to a controller. Throws std::runtime_error if nobody answers at that address.
std::unique_ptr<Connection> makeTcpConnection(const std::string& host, int port);
