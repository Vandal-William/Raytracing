#include <catch2/catch_test_macros.hpp>

#include <memory>

#include "colour/colour.h"
#include "geometry/plane.h"
#include "geometry/ray.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "math/vector.h"
#include "render/trace.h"
#include "scene/scene.h"
#include "test_helpers.h"

TEST_CASE("trace gives the whole colour when the light comes from the eye", "[trace]") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(1, 0, 0));
}

TEST_CASE("trace shades the sphere with the light at an angle", "[trace]") {
    Scene scene(Vector(0.6, 0, -0.8));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.8, 0, 0));
}

TEST_CASE("trace uses the normal where the ray hits", "[trace]") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(3, 0, 9), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.8, 0, 0));
}

TEST_CASE("trace gives black when the ray misses", "[trace]") {
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(6, 0, 9), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0, 0, 0));
}

TEST_CASE("trace gives the scene's background colour when the ray misses", "[trace]") {
    Scene scene(Vector(0, 0, -1), Colour(0.1, 0.2, 0.3));
    scene.add(std::make_unique<Sphere>(Vector(6, 0, 9), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.1, 0.2, 0.3));
}

// A white floor lit from straight up; a sphere sitting over x in [-2, 2] blocks the sun
// for y in [3, 7]. The camera ray hits the floor at (3, 0, 0), off to the side of the
// sphere, but the vertical ray from there up to the light passes right through it.
TEST_CASE("an object between a hit point and the light darkens it, but not to black", "[trace]") {
    Scene scene(Vector(0, 1, 0), Colour(0, 0, 0), 0.2);
    scene.add(std::make_unique<Plane>(Vector(0, 0, 0), Vector(0, 1, 0), Material(Colour(1, 1, 1))));
    scene.add(std::make_unique<Sphere>(Vector(0, 5, 0), 2, Material(Colour(0, 0, 0))));
    Ray ray(Vector(10, 8, 0), Vector(-9, -8, 0));

    requireColoursEqual(trace(ray, scene), Colour(0.2, 0.2, 0.2));
}
