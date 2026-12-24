#pragma once

#include <functional>
#include <memory>
#include <ostream>
#include <string>

#include "net/connection.h"

// Renders tiles for whichever controller answers, by the rules of RFC parts 03 and 04.
class Worker {
  public:
    // Opens a new connection to the controller, or throws a std::exception if it can't.
    using Connect = std::function<std::unique_ptr<Connection>()>;

    // What happens is written to log, one line at a time, for people to read.
    Worker(const std::string& group, const std::string& login, Connect connect, std::ostream& log);

    // Connects and serves, then waits a second and starts again, for ever: the worker also serves
    // every later render.
    void run();

    // Serves one connection, from "hello" until it closes. Whatever goes wrong is logged and ends
    // the connection.
    void serve(Connection& connection);

  private:
    std::string _group;
    std::string _login;
    Connect _connect;
    std::ostream& _log;
};
