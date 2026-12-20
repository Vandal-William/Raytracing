#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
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

static std::vector<Triangle> loadObjText(const std::string& text) {
    std::istringstream stream(text);
    return loadObjAsTriangles(stream, Vector(0, 0, 0), Material(Colour(1, 0, 0)));
}

// Vertices 1 to 3 are far away. When the face is read the last vertices are 4, 5 and 6, so
// -3 -2 -1 names those three, and not vertex 7, which comes after the face.
TEST_CASE("a negative index counts back from the last vertex read", "[obj]") {
    std::vector<Triangle> triangles = loadObjText(
        "v 100 0 0\nv 104 0 0\nv 100 0 4\n"
        "v 0 0 0\nv 4 0 0\nv 0 0 4\n"
        "f -3/1 -2/1 -1/1\n"
        "v 50 0 50\n");

    REQUIRE(triangles.size() == 1);
    REQUIRE(triangles[0].hit(Ray(Vector(1, 5, 1), Vector(0, -1, 0))).has_value());
}

TEST_CASE("a face with an index that names no vertex is an error", "[obj]") {
    for (const char* face : {"f 1 2 4", "f 0 1 2", "f 1 2 -4", "f 1 2 x", "f 1 2 99999999999"}) {
        INFO(face);
        REQUIRE_THROWS_AS(loadObjText(std::string("v 0 0 0\nv 4 0 0\nv 0 0 4\n") + face + "\n"),
                          std::runtime_error);
    }
}

TEST_CASE("a face with fewer than 3 vertices is an error", "[obj]") {
    REQUIRE_THROWS_AS(loadObjText("v 0 0 0\nv 4 0 0\nf 1 2\n"), std::runtime_error);
}

TEST_CASE("a vertex without 3 numbers is an error", "[obj]") {
    REQUIRE_THROWS_AS(loadObjText("v 0 0\n"), std::runtime_error);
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
