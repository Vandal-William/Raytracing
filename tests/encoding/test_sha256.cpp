#include <catch2/catch_test_macros.hpp>

#include <string>

#include "encoding/sha256.h"
#include "test_helpers.h"

TEST_CASE("sha256 of nothing is the hash the RFC gives for an empty file", "[sha256]") {
    REQUIRE(sha256Hex({}) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

// The two examples NIST publishes for FIPS 180-4. The second is 56 bytes long: its padding doesn't
// fit in the same 64-byte block.
TEST_CASE("sha256 matches the examples of the standard", "[sha256]") {
    REQUIRE(sha256Hex(bytesOf("abc")) ==
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    REQUIRE(sha256Hex(bytesOf("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")) ==
            "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

// NIST's long example: a million times the letter a, so many blocks.
TEST_CASE("sha256 matches the long example of the standard", "[sha256]") {
    REQUIRE(sha256Hex(bytesOf(std::string(1000000, 'a'))) ==
            "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
}
