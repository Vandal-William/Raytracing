#include <catch2/catch_test_macros.hpp>

#include "colour/colour.h"
#include "test_helpers.h"

// Compares with plain numbers, not requireColoursEqual: this test checks r(), g() and b() themselves.
TEST_CASE("a colour gives back its r, g and b", "[colour]") {
    Colour colour(1, 0.5, 0);

    REQUIRE(colour.r() == 1);
    REQUIRE(colour.g() == 0.5);
    REQUIRE(colour.b() == 0);
}

TEST_CASE("a number times a colour scales r, g and b", "[colour]") {
    requireColoursEqual(0.5 * Colour(1, 0.5, 0), Colour(0.5, 0.25, 0));
}

// The example of RFC part 02, section 2.3: clamp, times 255, then drop the fraction.
// 0.5 * 255 = 127.5 gives 127: rounding would give 128.
TEST_CASE("a colour component becomes a byte by clamping, then truncating", "[colour]") {
    REQUIRE(colourToByte(1.2) == 255);
    REQUIRE(colourToByte(0.5) == 127);
    REQUIRE(colourToByte(-0.1) == 0);
}
