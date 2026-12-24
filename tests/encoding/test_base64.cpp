#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "encoding/base64.h"
#include "test_helpers.h"

// RFC 4648 section 10: every length modulo 3, so every amount of padding.
static const std::vector<std::pair<std::string, std::string>> rfcVectors = {
    {"", ""},
    {"f", "Zg=="},
    {"fo", "Zm8="},
    {"foo", "Zm9v"},
    {"foob", "Zm9vYg=="},
    {"fooba", "Zm9vYmE="},
    {"foobar", "Zm9vYmFy"},
};

TEST_CASE("base64 encodes the vectors of RFC 4648", "[base64]") {
    for (const auto& [plain, encoded] : rfcVectors) {
        REQUIRE(base64Encode(bytesOf(plain)) == encoded);
    }
}

TEST_CASE("base64 decodes the vectors of RFC 4648", "[base64]") {
    for (const auto& [plain, encoded] : rfcVectors) {
        REQUIRE(base64Decode(encoded) == bytesOf(plain));
    }
}

// 0xfb 0xff 0xfe is 111110 111111 111111 111110: values 62, 63, 63 and 62, which are '+' and '/'.
TEST_CASE("base64 handles bytes above 127 and the last two characters of its alphabet", "[base64]") {
    std::vector<std::byte> bytes = {std::byte{0xfb}, std::byte{0xff}, std::byte{0xfe}};

    REQUIRE(base64Encode(bytes) == "+//+");
    REQUIRE(base64Decode("+//+") == bytes);
}

TEST_CASE("base64 refuses text that is not base64", "[base64]") {
    for (const char* text : {"Zg=", "Zg", "Z", "Zm9*", "Zm9v\n", "Zm 9", "Z===", "====", "Zg==Zg==", "Z=g="}) {
        INFO(text);
        REQUIRE_THROWS_AS(base64Decode(text), std::runtime_error);
    }
}
