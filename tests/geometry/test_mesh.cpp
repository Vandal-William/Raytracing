#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>
#include <vector>

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/mesh.h"
#include "geometry/ray.h"
#include "geometry/triangle.h"
#include "io/obj_loader.h"
#include "material/material.h"
#include "math/vector.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

static const std::string fixturesDir = FIXTURES_DIR;

// --- loadObjAsTriangles tests ---

TEST_CASE("loading a triangular .obj produces one triangle", "[obj]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/triangle.obj", Vector(0, 0, 0), Material(Colour(1, 0, 0)));

    REQUIRE(triangles.size() == 1);
}

TEST_CASE("loading a quad .obj produces two triangles via fan triangulation", "[obj]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/quad.obj", Vector(0, 0, 0), Material(Colour(1, 0, 0)));

    REQUIRE(triangles.size() == 2);
}

TEST_CASE("a ray hits a triangle loaded from .obj", "[obj]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/triangle.obj", Vector(0, 0, 0), Material(Colour(1, 0, 0)));

    Ray ray(Vector(1, 5, 1), Vector(0, -1, 0));
    std::optional<Hit> h = triangles[0].hit(ray);

    REQUIRE(h.has_value());
    REQUIRE_THAT(h->t, WithinAbs(5, tolerance));
    requireVectorsEqual(h->point, Vector(1, 0, 1));
}

TEST_CASE("a ray hits through both triangles of a loaded quad", "[obj]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/quad.obj", Vector(0, 0, 0), Material(Colour(1, 0, 0)));

    Ray ray(Vector(2, 5, 2), Vector(0, -1, 0));
    bool hitAny = false;
    for (const Triangle& tri : triangles) {
        if (tri.hit(ray).has_value()) {
            hitAny = true;
            break;
        }
    }
    REQUIRE(hitAny);
}

TEST_CASE("position offsets the loaded vertices", "[obj]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/triangle.obj", Vector(0, 10, 0), Material(Colour(1, 0, 0)));

    Ray ray(Vector(1, 15, 1), Vector(0, -1, 0));
    std::optional<Hit> h = triangles[0].hit(ray);

    REQUIRE(h.has_value());
    REQUIRE_THAT(h->t, WithinAbs(5, tolerance));
    requireVectorsEqual(h->point, Vector(1, 10, 1));
}

// --- Mesh tests ---

TEST_CASE("Mesh::hit returns the nearest triangle hit", "[mesh]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/quad.obj", Vector(0, 0, 0), Material(Colour(0, 1, 0)));

    Mesh mesh(triangles);
    Ray ray(Vector(2, 5, 2), Vector(0, -1, 0));
    std::optional<Hit> h = mesh.hit(ray);

    REQUIRE(h.has_value());
    REQUIRE_THAT(h->t, WithinAbs(5, tolerance));
    requireVectorsEqual(h->point, Vector(2, 0, 2));
    requireColoursEqual(h->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("Mesh::hit returns nothing when the ray misses all triangles", "[mesh]") {
    std::vector<Triangle> triangles =
        loadObjAsTriangles(fixturesDir + "/triangle.obj", Vector(0, 0, 0), Material(Colour(1, 0, 0)));

    Mesh mesh(triangles);
    Ray ray(Vector(100, 5, 100), Vector(0, -1, 0));

    REQUIRE_FALSE(mesh.hit(ray).has_value());
}
