#include "net/tcp_listener.h"

#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <stdexcept>
#include <string>

#include "net/tcp_connection.h"

namespace {
std::runtime_error listenerError(const std::string& what) {
    return std::runtime_error("listener: " + what + ": " + std::strerror(errno));
}
}  // namespace

TcpListener::TcpListener(int port) : _socket(::socket(AF_INET, SOCK_STREAM, 0)) {
    if (_socket < 0) {
        throw listenerError("cannot create a socket");
    }

    // Lets a controller restart at once on the port of the one before it.
    int yes = 1;
    ::setsockopt(_socket, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(static_cast<std::uint16_t>(port));
    if (::bind(_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) != 0 ||
        ::listen(_socket, SOMAXCONN) != 0) {
        std::runtime_error error = listenerError("cannot listen on port " + std::to_string(port));
        ::close(_socket);
        throw error;
    }
}

TcpListener::~TcpListener() { ::close(_socket); }

std::unique_ptr<Connection> TcpListener::accept() {
    while (true) {
        int client = ::accept(_socket, nullptr, nullptr);
        if (client >= 0) {
            return std::make_unique<TcpConnection>(client);
        }
        // ECONNABORTED: that client left before we got to it. The next one is still welcome.
        if (errno != EINTR && errno != ECONNABORTED) {
            throw listenerError("cannot accept a connection");
        }
    }
}

int TcpListener::port() const {
    sockaddr_in address{};
    socklen_t size = sizeof(address);
    if (::getsockname(_socket, reinterpret_cast<sockaddr*>(&address), &size) != 0) {
        throw listenerError("cannot read the port");
    }
    return ntohs(address.sin_port);
}

std::unique_ptr<Listener> makeTcpListener(int port) { return std::make_unique<TcpListener>(port); }
