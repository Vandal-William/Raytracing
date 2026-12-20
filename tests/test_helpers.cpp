#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

using Catch::Matchers::WithinAbs;

const double tolerance = 1e-9;

void requireVectorsEqual(const Vector& actual, const Vector& expected) {
    REQUIRE_THAT(actual.x(), WithinAbs(expected.x(), tolerance));
    REQUIRE_THAT(actual.y(), WithinAbs(expected.y(), tolerance));
    REQUIRE_THAT(actual.z(), WithinAbs(expected.z(), tolerance));
}

void requireColoursEqual(const Colour& actual, const Colour& expected) {
    REQUIRE_THAT(actual.r(), WithinAbs(expected.r(), tolerance));
    REQUIRE_THAT(actual.g(), WithinAbs(expected.g(), tolerance));
    REQUIRE_THAT(actual.b(), WithinAbs(expected.b(), tolerance));
}

Ray testCameraRay() {
    return Ray(Vector(0, 0, -1), Vector(0, 0, 1));
}

std::vector<std::byte> bytesOf(const std::string& text) {
    std::vector<std::byte> bytes;
    for (char character : text) {
        bytes.push_back(static_cast<std::byte>(character));
    }
    return bytes;
}
