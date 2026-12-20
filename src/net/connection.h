#pragma once

#include <optional>
#include <string>

// An open connection that carries whole messages. The framing of RFC part 03, rule 2 (a 4-byte
// big-endian length, then that many bytes of JSON) is already done: callers never see raw bytes.
//
// One thread may receive while another one sends or closes. Two threads must not send at once.
class Connection {
  public:
    virtual ~Connection() = default;

    // Waits for one whole message and returns its JSON, without the length. Returns std::nullopt if
    // the connection is closed, by the peer between two messages or by close().
    // Throws std::runtime_error if the length is 0 or over 64 MiB, if the bytes aren't valid JSON,
    // or if the connection breaks: the caller must then close it.
    virtual std::optional<std::string> receiveMessage() = 0;

    // Sends jsonBody, a JSON object already written as text, with its length in front.
    // Throws std::runtime_error if it can't be sent: the peer is gone, or jsonBody is over 64 MiB.
    virtual void sendMessage(const std::string& jsonBody) = 0;

    // Ends the connection, and wakes up a receiveMessage waiting in another thread.
    virtual void close() = 0;

    // False once close() was called, or once the peer is known to be gone.
    virtual bool isOpen() const = 0;
};
