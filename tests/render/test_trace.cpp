#include <catch2/catch_test_macros.hpp>

#include <cmath>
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

// A mirror facing the camera at z = 1 bounces the ray (0,0,-1)->(0,0,1) straight back
// (R = D - 2(D.N)N with D = (0,0,1), N = (0,0,-1) gives R = (0,0,-1)), through a red
// sphere at z = -6, r = 5. That sphere's near surface, hit at (0,0,-1), faces the mirror
// (normal (0,0,1)); any light with a positive z component needed to reach it must cross
// the infinite mirror plane first, so it is always in shadow here and lit only by
// ambient: 0.5 * (1,0,0) = (0.5,0,0).
// The mirror itself faces away from the light (N.L = -0.8), so its own colour is its ambient
// alone: 0.5 * (0,1,0) = (0,0.5,0). The reflection is added to it (RFC part 02):
// (0,0.5,0) + 1 * (0.5,0,0) = (0.5,0.5,0).
TEST_CASE("a perfect mirror adds all of what its reflected ray sees to its own colour", "[trace]") {
    Scene scene(Vector(0.6, 0, 0.8), Colour(0, 0, 0), 0.5, 2);
    scene.add(std::make_unique<Plane>(Vector(0, 0, 1), Vector(0, 0, -1), Material(Colour(0, 1, 0), 1.0)));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, -6), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.5, 0.5, 0));
}

// Same scene, but the mirror's reflectivity is 0.3. Its own colour is still its ambient,
// (0,0.5,0), and is not dimmed: the 0.3 share of the reflected (0.5,0,0) is added to it,
// (0,0.5,0) + 0.3*(0.5,0,0) = (0.15,0.5,0).
TEST_CASE("an intermediate reflectivity adds its share of the reflection to the local shading", "[trace]") {
    Scene scene(Vector(0.6, 0, 0.8), Colour(0, 0, 0), 0.5, 2);
    scene.add(std::make_unique<Plane>(Vector(0, 0, 1), Vector(0, 0, -1), Material(Colour(0, 1, 0), 0.3)));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, -6), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.15, 0.5, 0));
}

// With no bounce allowed, the mirror keeps its own colour, its ambient 0.5 * (0,1,0), and not
// the sky's.
TEST_CASE("a mirror past maxReflections keeps its own colour instead of bouncing further", "[trace]") {
    Scene scene(Vector(0.6, 0, 0.8), Colour(0.2, 0.3, 0.4), 0.5, 0);
    scene.add(std::make_unique<Plane>(Vector(0, 0, 1), Vector(0, 0, -1), Material(Colour(0, 1, 0), 1.0)));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, -6), 5, Material(Colour(1, 0, 0))));
    Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(0, 0.5, 0));
}

// The check pixels of the RFC's conformance scenes "shadow" and "mirror": a grey floor, 0.5, under
// ambient 0.1 and a sky of (0.45, 0.62, 0.85). The sun gives N.L = 1.5 / sqrt(3.89).
static Scene conformanceFloor(double reflectivity, int maxReflections) {
    Scene scene(Vector(-1, 1.5, -0.8), Colour(0.45, 0.62, 0.85), 0.1, maxReflections);
    scene.add(std::make_unique<Plane>(Vector(0, -1, 0), Vector(0, 1, 0),
                                      Material(Colour(0.5, 0.5, 0.5), reflectivity)));
    return scene;
}

static const double litFloor = 0.5 * (0.1 + 1.5 / std::sqrt(3.89));

TEST_CASE("ambient adds to the sunlight on a lit surface", "[trace]") {
    Ray ray(Vector(0, 0, -1), Vector(0, -1, 1));

    requireColoursEqual(trace(ray, conformanceFloor(0, 0)), Colour(litFloor, litFloor, litFloor));
}

// The reflection is added to the surface's own colour, which is not dimmed to make room for it.
TEST_CASE("a polished surface adds its share of the reflection to its own colour", "[trace]") {
    Ray ray(Vector(0, 0, -1), Vector(0, -1, 1));

    requireColoursEqual(trace(ray, conformanceFloor(0.5, 1)),
                        Colour(litFloor + 0.5 * 0.45, litFloor + 0.5 * 0.62, litFloor + 0.5 * 0.85));
}

TEST_CASE("a polished surface past maxReflections keeps its own colour alone", "[trace]") {
    Ray ray(Vector(0, 0, -1), Vector(0, -1, 1));

    requireColoursEqual(trace(ray, conformanceFloor(0.5, 0)), Colour(litFloor, litFloor, litFloor));
}
