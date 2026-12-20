#include "net/tcp_connection.h"

#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>
#include <unistd.h>

#include <nlohmann/json.hpp>

#include <cerrno>
#include <cstring>
#include <memory>
#include <stdexcept>

#include "net/listener.h"

namespace {
constexpr std::size_t kMaxMessageSize = 64 * 1024 * 1024;
constexpr std::size_t kLengthSize = 4;
}  // namespace

TcpConnection::TcpConnection(int socket) : _socket(socket), _open(true) {
    // Without this, a small message can wait for the peer to acknowledge the one before it.
    int yes = 1;
    ::setsockopt(_socket, IPPROTO_TCP, TCP_NODELAY, &yes, sizeof(yes));
}

TcpConnection::~TcpConnection() { ::close(_socket); }

std::size_t TcpConnection::readBytes(char* bytes, std::size_t size) {
    std::size_t total = 0;
    while (total < size) {
        ssize_t count = ::recv(_socket, bytes + total, size - total, 0);
        if (count == 0) {
            break;
        }
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            _open = false;
            throw std::runtime_error(std::string("connection: cannot receive: ") + std::strerror(errno));
        }
        total += static_cast<std::size_t>(count);
    }
    return total;
}

std::optional<std::string> TcpConnection::receiveMessage() {
    unsigned char lengthBytes[kLengthSize];
    std::size_t received = readBytes(reinterpret_cast<char*>(lengthBytes), kLengthSize);
    if (received < kLengthSize) {
        _open = false;
        if (received == 0) {
            return std::nullopt;
        }
        throw std::runtime_error("connection: closed in the middle of a message");
    }

    std::size_t length = 0;
    for (unsigned char byte : lengthBytes) {
        length = (length << 8) | byte;
    }
    if (length == 0 || length > kMaxMessageSize) {
        throw std::runtime_error("connection: a message cannot be " + std::to_string(length) + " bytes long");
    }

    std::string body(length, '\0');
    if (readBytes(body.data(), length) < length) {
        _open = false;
        throw std::runtime_error("connection: closed in the middle of a message");
    }
    if (!nlohmann::json::accept(body)) {
        throw std::runtime_error("connection: received bytes that are not JSON");
    }
    return body;
}

void TcpConnection::sendMessage(const std::string& jsonBody) {
    if (jsonBody.empty() || jsonBody.size() > kMaxMessageSize) {
        throw std::runtime_error("connection: a message cannot be " + std::to_string(jsonBody.size()) +
                                 " bytes long");
    }

    std::string bytes;
    bytes.reserve(kLengthSize + jsonBody.size());
    for (int shift = 24; shift >= 0; shift -= 8) {
        bytes += static_cast<char>((jsonBody.size() >> shift) & 255);
    }
    bytes += jsonBody;

    std::size_t total = 0;
    while (total < bytes.size()) {
        // MSG_NOSIGNAL: a peer that is gone is an error here, not a signal that kills the program.
        ssize_t count = ::send(_socket, bytes.data() + total, bytes.size() - total, MSG_NOSIGNAL);
        if (count < 0) {
            if (errno == EINTR) {
                continue;
            }
            _open = false;
            throw std::runtime_error(std::string("connection: cannot send: ") + std::strerror(errno));
        }
        total += static_cast<std::size_t>(count);
    }
}

// Only shuts the socket down: freeing its number here could hand it to another connection while a
// thread still receives on it. The destructor frees it.
void TcpConnection::close() {
    _open = false;
    ::shutdown(_socket, SHUT_RDWR);
}

bool TcpConnection::isOpen() const { return _open; }

std::unique_ptr<Connection> makeTcpConnection(const std::string& host, int port) {
    const std::string where = host + ":" + std::to_string(port);

    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    addrinfo* found = nullptr;
    int error = ::getaddrinfo(host.c_str(), std::to_string(port).c_str(), &hints, &found);
    if (error != 0) {
        throw std::runtime_error("connection: cannot find " + where + ": " + ::gai_strerror(error));
    }
    std::unique_ptr<addrinfo, decltype(&::freeaddrinfo)> addresses(found, &::freeaddrinfo);

    // A name may have several addresses, such as one IPv6 and one IPv4: the first to answer wins.
    std::string reason = "no address";
    for (const addrinfo* address = addresses.get(); address != nullptr; address = address->ai_next) {
        int socket = ::socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (socket < 0) {
            reason = std::strerror(errno);
            continue;
        }
        if (::connect(socket, address->ai_addr, address->ai_addrlen) == 0) {
            return std::make_unique<TcpConnection>(socket);
        }
        reason = std::strerror(errno);
        ::close(socket);
    }
    throw std::runtime_error("connection: cannot connect to " + where + ": " + reason);
}
