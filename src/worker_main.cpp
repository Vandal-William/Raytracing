#include <iostream>
#include <stdexcept>
#include <string>

#include "net/listener.h"
#include "worker/worker.h"

namespace {

struct Options {
    std::string host;
    int port;
    std::string group;
    std::string login;
};

// The value of the argument written NAME=value.
std::string argument(int argc, char* argv[], const std::string& name) {
    const std::string start = name + "=";
    for (int i = 1; i < argc; ++i) {
        const std::string text = argv[i];
        if (text.compare(0, start.size(), start) == 0 && text.size() > start.size()) {
            return text.substr(start.size());
        }
    }
    throw std::runtime_error(name + " is missing");
}

int parsePort(const std::string& text) {
    if (text.empty() || text.size() > 5 || text.find_first_not_of("0123456789") != std::string::npos ||
        std::stoi(text) < 1 || std::stoi(text) > 65535) {
        throw std::runtime_error("CONTROLLER needs a port from 1 to 65535, as in localhost:24600");
    }
    return std::stoi(text);
}

Options parseOptions(int argc, char* argv[]) {
    const std::string controller = argument(argc, argv, "CONTROLLER");
    const std::size_t colon = controller.rfind(':');
    if (colon == std::string::npos || colon == 0) {
        throw std::runtime_error("CONTROLLER must be host:port, as in localhost:24600");
    }
    return Options{controller.substr(0, colon), parsePort(controller.substr(colon + 1)),
                   argument(argc, argv, "GROUP"), argument(argc, argv, "LOGIN")};
}

}  // namespace

int main(int argc, char* argv[]) {
    Options options;
    try {
        options = parseOptions(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n"
                  << "usage: " << argv[0] << " CONTROLLER=<host:port> GROUP=<group> LOGIN=<login>\n";
        return 1;
    }

    Worker worker(
        options.group, options.login,
        [&options] { return makeTcpConnection(options.host, options.port); }, std::cout);
    worker.run();
}
