#include "encoding/base64.h"

#include <algorithm>
#include <cstdint>
#include <stdexcept>

namespace {

const std::string alphabet = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

// The 6 bits a character of the alphabet stands for.
std::uint32_t valueOf(char character) {
    if (character >= 'A' && character <= 'Z') return character - 'A';
    if (character >= 'a' && character <= 'z') return character - 'a' + 26;
    if (character >= '0' && character <= '9') return character - '0' + 52;
    if (character == '+') return 62;
    if (character == '/') return 63;
    throw std::runtime_error("base64: a character outside the alphabet");
}

}  // namespace

// Every 3 bytes are 24 bits, written as 4 characters of 6 bits.
std::string base64Encode(const std::vector<std::byte>& bytes) {
    std::string text;
    text.reserve((bytes.size() + 2) / 3 * 4);

    for (std::size_t start = 0; start < bytes.size(); start += 3) {
        std::size_t count = std::min<std::size_t>(3, bytes.size() - start);

        std::uint32_t group = 0;
        for (std::size_t i = 0; i < 3; ++i) {
            group = group << 8;
            if (i < count) {
                group |= std::to_integer<std::uint32_t>(bytes[start + i]);
            }
        }

        text += alphabet[(group >> 18) & 63];
        text += alphabet[(group >> 12) & 63];
        text += count > 1 ? alphabet[(group >> 6) & 63] : '=';
        text += count > 2 ? alphabet[group & 63] : '=';
    }

    return text;
}

std::vector<std::byte> base64Decode(const std::string& text) {
    if (text.size() % 4 != 0) {
        throw std::runtime_error("base64: the length is not a multiple of 4");
    }

    std::size_t padding = 0;
    if (!text.empty() && text[text.size() - 1] == '=') {
        padding = text[text.size() - 2] == '=' ? 2 : 1;
    }
    std::size_t characters = text.size() - padding;

    std::vector<std::byte> bytes;
    bytes.reserve(text.size() / 4 * 3);

    for (std::size_t start = 0; start < text.size(); start += 4) {
        std::uint32_t group = 0;
        for (std::size_t i = start; i < start + 4; ++i) {
            // A '=' before the padding is refused here: it isn't in the alphabet.
            group = (group << 6) | (i < characters ? valueOf(text[i]) : 0);
        }
        bytes.push_back(static_cast<std::byte>((group >> 16) & 255));
        bytes.push_back(static_cast<std::byte>((group >> 8) & 255));
        bytes.push_back(static_cast<std::byte>(group & 255));
    }

    bytes.resize(bytes.size() - padding);
    return bytes;
}
