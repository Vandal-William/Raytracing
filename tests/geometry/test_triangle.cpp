#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/triangle.h"
#include "material/material.h"
#include "math/vector.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

// A right triangle in the y = 0 plane: A(0,0,0), B(0,0,4), C(4,0,0), facing up.
// Its hypotenuse is the line x + z = 4, so a point is inside when x >= 0, z >= 0, x + z <= 4.
TEST_CASE("a ray going down hits the triangle inside its edges", "[triangle]") {
    Triangle triangle(Vector(0, 0, 0), Vector(0, 0, 4), Vector(4, 0, 0), Material(Colour(0, 1, 0)));
    Ray ray(Vector(1, 8, 1), Vector(0, -1, 0));

    std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(8, tolerance));
    requireVectorsEqual(hit->point, Vector(1, 0, 1));
    requireVectorsEqual(hit->normal, Vector(0, 1, 0));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray that hits the triangle's plane outside its edges misses", "[triangle]") {
    Triangle triangle(Vector(0, 0, 0), Vector(0, 0, 4), Vector(4, 0, 0), Material(Colour(0, 1, 0)));
    Ray ray(Vector(3, 8, 3), Vector(0, -1, 0));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

TEST_CASE("a ray parallel to the triangle's plane misses it", "[triangle]") {
    Triangle triangle(Vector(0, 0, 0), Vector(0, 0, 4), Vector(4, 0, 0), Material(Colour(0, 1, 0)));
    Ray ray(Vector(1, 8, 1), Vector(1, 0, 0));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

TEST_CASE("a triangle behind the ray's origin is missed", "[triangle]") {
    Triangle triangle(Vector(0, 0, 0), Vector(0, 0, 4), Vector(4, 0, 0), Material(Colour(0, 1, 0)));
    Ray ray(Vector(1, -8, 1), Vector(0, -1, 0));

    REQUIRE_FALSE(triangle.hit(ray).has_value());
}

// The same triangle seen from below: the side it is seen from is the side that is lit.
TEST_CASE("a triangle's normal faces the ray, whichever side it is hit from", "[triangle]") {
    Triangle triangle(Vector(0, 0, 0), Vector(0, 0, 4), Vector(4, 0, 0), Material(Colour(0, 1, 0)));
    Ray ray(Vector(1, -8, 1), Vector(0, 1, 0));

    std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->normal, Vector(0, -1, 0));
}
