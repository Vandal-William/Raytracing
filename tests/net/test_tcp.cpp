#include <catch2/catch_test_macros.hpp>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <chrono>
#include <future>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <thread>

#include "net/listener.h"
#include "net/tcp_listener.h"

using namespace std::chrono_literals;

namespace {

// A plain socket, to send the bytes a correct TcpConnection never would, and to see those it sends.
class RawClient {
  public:
    explicit RawClient(int port) : _socket(::socket(AF_INET, SOCK_STREAM, 0)) {
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(static_cast<uint16_t>(port));
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        REQUIRE(::connect(_socket, reinterpret_cast<sockaddr*>(&address), sizeof(address)) == 0);
    }

    ~RawClient() { hangUp(); }

    void send(const std::string& bytes) {
        REQUIRE(::send(_socket, bytes.data(), bytes.size(), 0) == static_cast<ssize_t>(bytes.size()));
    }

    std::string receive(std::size_t size) {
        std::string bytes(size, '\0');
        REQUIRE(::recv(_socket, bytes.data(), size, MSG_WAITALL) == static_cast<ssize_t>(size));
        return bytes;
    }

    void hangUp() {
        if (_socket >= 0) {
            ::close(_socket);
        }
        _socket = -1;
    }

  private:
    int _socket;
};

// Both ends of one TCP connection.
struct Pair {
    std::unique_ptr<Connection> client;
    std::unique_ptr<Connection> server;
};

Pair connectedPair() {
    TcpListener listener(0);
    std::unique_ptr<Connection> client = makeTcpConnection("127.0.0.1", listener.port());
    return Pair{std::move(client), listener.accept()};
}

}  // namespace

TEST_CASE("messages cross a TCP connection both ways, whole and in order", "[tcp]") {
    Pair pair = connectedPair();

    pair.client->sendMessage(R"({"type":"ready"})");
    pair.client->sendMessage(R"({"type":"second"})");
    pair.server->sendMessage(R"({"type":"idle"})");

    REQUIRE(pair.server->receiveMessage() == R"({"type":"ready"})");
    REQUIRE(pair.server->receiveMessage() == R"({"type":"second"})");
    REQUIRE(pair.client->receiveMessage() == R"({"type":"idle"})");
}

TEST_CASE("a message of several megabytes arrives whole", "[tcp]") {
    Pair pair = connectedPair();
    const std::string message = "\"" + std::string(5000000, 'a') + "\"";

    std::thread sender([&] { pair.client->sendMessage(message); });
    std::optional<std::string> received = pair.server->receiveMessage();
    sender.join();

    REQUIRE(received.has_value());
    REQUIRE((*received == message));
}

// {"type":"ready"} is 16 characters, so its length is 00 00 00 10.
TEST_CASE("a message starts with its length on 4 bytes, big-endian", "[tcp]") {
    TcpListener listener(0);
    RawClient client(listener.port());
    std::unique_ptr<Connection> server = listener.accept();

    server->sendMessage(R"({"type":"ready"})");

    REQUIRE(client.receive(20) == std::string("\x00\x00\x00\x10", 4) + R"({"type":"ready"})");
}

TEST_CASE("a message cut in pieces by TCP is put together again", "[tcp]") {
    TcpListener listener(0);
    RawClient client(listener.port());
    std::unique_ptr<Connection> server = listener.accept();

    std::thread sender([&] {
        client.send(std::string("\x00\x00", 2));
        std::this_thread::sleep_for(20ms);
        client.send(std::string("\x00\x10", 2) + R"({"type")");
        std::this_thread::sleep_for(20ms);
        client.send(R"(:"ready"})");
    });
    std::optional<std::string> received = server->receiveMessage();
    sender.join();

    REQUIRE(received == R"({"type":"ready"})");
}

// 64 MiB is 67 108 864 = 04 00 00 00 in hexadecimal, so one more byte is 04 00 00 01.
TEST_CASE("a length of 0, or over 64 MiB, is refused", "[tcp]") {
    for (const std::string& length : {std::string("\x00\x00\x00\x00", 4), std::string("\x04\x00\x00\x01", 4),
                                      std::string("\xff\xff\xff\xff", 4)}) {
        TcpListener listener(0);
        RawClient client(listener.port());
        std::unique_ptr<Connection> server = listener.accept();

        client.send(length);

        REQUIRE_THROWS_AS(server->receiveMessage(), std::runtime_error);
    }
}

TEST_CASE("bytes that are not JSON are refused", "[tcp]") {
    TcpListener listener(0);
    RawClient client(listener.port());
    std::unique_ptr<Connection> server = listener.accept();

    client.send(std::string("\x00\x00\x00\x05", 4) + "hello");

    REQUIRE_THROWS_AS(server->receiveMessage(), std::runtime_error);
}

TEST_CASE("a message over 64 MiB is not sent", "[tcp]") {
    Pair pair = connectedPair();

    REQUIRE_THROWS_AS(pair.client->sendMessage(std::string(67108865, ' ')), std::runtime_error);
}

TEST_CASE("a peer that closes between two messages ends the connection", "[tcp]") {
    Pair pair = connectedPair();
    REQUIRE(pair.server->isOpen());

    pair.client->close();

    REQUIRE_FALSE(pair.client->isOpen());
    REQUIRE(pair.server->receiveMessage() == std::nullopt);
    REQUIRE_FALSE(pair.server->isOpen());
}

TEST_CASE("a peer that closes in the middle of a message is an error", "[tcp]") {
    for (const std::string& start : {std::string("\x00\x00", 2), std::string("\x00\x00\x00\x10{", 5)}) {
        TcpListener listener(0);
        RawClient client(listener.port());
        std::unique_ptr<Connection> server = listener.accept();

        client.send(start);
        client.hangUp();

        REQUIRE_THROWS_AS(server->receiveMessage(), std::runtime_error);
    }
}

TEST_CASE("closing a connection wakes up the thread that receives on it", "[tcp]") {
    Pair pair = connectedPair();
    std::future<std::optional<std::string>> received =
        std::async(std::launch::async, [&] { return pair.client->receiveMessage(); });
    std::this_thread::sleep_for(20ms);

    pair.client->close();

    REQUIRE(received.wait_for(5s) == std::future_status::ready);
    REQUIRE(received.get() == std::nullopt);
}

// The first sends may still fit in the system's buffers. What matters is that they end in an
// exception, and not in the SIGPIPE signal, which would kill the program.
TEST_CASE("sending to a peer that is gone is an error", "[tcp]") {
    Pair pair = connectedPair();
    pair.server.reset();

    auto sendMany = [&] {
        for (int i = 0; i < 100; ++i) {
            pair.client->sendMessage(R"({"type":"ready"})");
            std::this_thread::sleep_for(5ms);
        }
    };

    REQUIRE_THROWS_AS(sendMany(), std::runtime_error);
}

TEST_CASE("connecting where nobody listens is an error", "[tcp]") {
    int freePort = TcpListener(0).port();

    REQUIRE_THROWS_AS(makeTcpConnection("127.0.0.1", freePort), std::runtime_error);
}

TEST_CASE("connecting by name works as by address", "[tcp]") {
    TcpListener listener(0);

    REQUIRE(makeTcpConnection("localhost", listener.port())->isOpen());
}

TEST_CASE("listening on a port already taken is an error", "[tcp]") {
    TcpListener listener(0);

    REQUIRE_THROWS_AS(makeTcpListener(listener.port()), std::runtime_error);
}
