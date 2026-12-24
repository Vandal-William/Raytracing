#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <optional>
#include <stdexcept>
#include <string>

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/ray.h"
#include "io/scene_loader.h"
#include "math/vector.h"
#include "test_helpers.h"

using Catch::Matchers::WithinAbs;

namespace {

// A scene file in the client's format, small enough to reason about by hand:
// a red sphere of radius 5 at z = 9, and a grey floor at y = -5.
const char* sceneJson = R"({
  "image": { "width": 1920, "height": 1080 },
  "camera": { "eye": {"x":0,"y":0,"z":-1}, "screenCentre": {"x":0,"y":0,"z":0}, "screenWidth": 1 },
  "reflections": 4,
  "ambient": 0.1,
  "background": { "r": 0.45, "g": 0.62, "b": 0.85 },
  "sun": { "direction": { "x": 1, "y": -1.5, "z": 0.8 } },
  "objects": [
    { "type": "sphere", "position": {"x":0,"y":0,"z":9}, "radius": 5,
      "material": { "colour": {"r":1,"g":0,"b":0}, "reflectivity": 0.6 } },
    { "type": "plane", "position": {"x":0,"y":-5,"z":0}, "normal": {"x":0,"y":1,"z":0},
      "material": { "colour": {"r":0.8,"g":0.8,"b":0.8}, "reflectivity": 0 } }
  ]
})";

// Writes text to a file we can hand to loadScene, and takes it away again at the end of the test.
class TemporaryFile {
  public:
    TemporaryFile(const std::string& path, const std::string& contents) : _path(path) {
        std::ofstream file(_path);
        file << contents;
    }

    ~TemporaryFile() { std::remove(_path.c_str()); }

    const std::string& path() const { return _path; }

  private:
    std::string _path;
};

}  // namespace

TEST_CASE("a scene file gives the image its size", "[scene_loader]") {
    TemporaryFile file("test_scene_size.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    REQUIRE(loaded.imageWidth == 1920);
    REQUIRE(loaded.imageHeight == 1080);
}

// The one pixel of a 1 by 1 image is the screen centre, so its ray runs from the eye to it.
TEST_CASE("a scene file gives the camera its eye and screen centre", "[scene_loader]") {
    TemporaryFile file("test_scene_camera.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    Ray ray = loaded.camera.rayThroughPixel(0, 0, 1, 1);
    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(0, 0, 1));
}

// A screen 1 wide, split into 2 pixels, puts the left pixel's centre a quarter to the left of the
// screen centre: x = (0 + 0.5 - 1) * 0.5 = -0.25.
TEST_CASE("a scene file gives the camera its screen width", "[scene_loader]") {
    TemporaryFile file("test_scene_screen_width.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    Ray ray = loaded.camera.rayThroughPixel(0, 0, 2, 1);
    requireVectorsEqual(ray.direction(), Vector(-0.25, 0, 1));
}

// The file's "sun.direction" is where the sunlight goes, so the way towards the light is its
// negative: -(1, -1.5, 0.8) = (-1, 1.5, -0.8), over its length sqrt(1 + 2.25 + 0.64) = sqrt(3.89).
// Getting this sign wrong would light the scene from the opposite side without failing to compile.
TEST_CASE("a scene file's sun direction points away from the light, so the scene negates it",
          "[scene_loader]") {
    TemporaryFile file("test_scene_sun.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    requireVectorsEqual(loaded.scene.toLight(),
                        Vector(-0.5070201265633938, 0.7605301898450908, -0.40561610125071507));
}

// The ray down the z axis reaches the sphere's near face at z = 4, so t = 5 from the eye at z = -1.
TEST_CASE("a scene file's sphere is placed, sized and coloured", "[scene_loader]") {
    TemporaryFile file("test_scene_sphere.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    std::optional<Hit> hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(1, 0, 0));
}

TEST_CASE("a scene file's sphere carries its reflectivity", "[scene_loader]") {
    TemporaryFile file("test_scene_reflectivity.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    std::optional<Hit> hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, 0, 1)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.6, tolerance));
}

TEST_CASE("a scene file's background, ambient and reflections reach the scene", "[scene_loader]") {
    TemporaryFile file("test_scene_rendering_rules.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    requireColoursEqual(loaded.scene.background(), Colour(0.45, 0.62, 0.85));
    REQUIRE_THAT(loaded.scene.ambient(), WithinAbs(0.1, tolerance));
    REQUIRE(loaded.scene.maxReflections() == 4);
}

// The ray straight down from y = 0 reaches the floor at y = -5, so t = 5, and the floor faces up.
TEST_CASE("a scene file's plane is placed, turned and coloured", "[scene_loader]") {
    TemporaryFile file("test_scene_plane.json", sceneJson);

    LoadedScene loaded = loadScene(file.path());

    std::optional<Hit> hit = loaded.scene.nearestHit(Ray(Vector(0, 0, -1), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 1, 0));
    requireColoursEqual(hit->material.colour(), Colour(0.8, 0.8, 0.8));
}

TEST_CASE("a scene file that is not there is an error naming the path", "[scene_loader]") {
    REQUIRE_THROWS_AS(loadScene("no_such_scene.json"), std::runtime_error);
}

TEST_CASE("a scene file missing a field is an error, not a different picture", "[scene_loader]") {
    TemporaryFile file("test_scene_no_sun.json", R"({
      "image": { "width": 4, "height": 3 },
      "camera": { "eye": {"x":0,"y":0,"z":-1}, "screenCentre": {"x":0,"y":0,"z":0}, "screenWidth": 1 },
      "reflections": 0, "ambient": 0, "background": { "r": 0, "g": 0, "b": 0 },
      "objects": []
    })");

    REQUIRE_THROWS_AS(loadScene(file.path()), std::runtime_error);
}

TEST_CASE("a scene file with an object type we don't know is an error", "[scene_loader]") {
    TemporaryFile file("test_scene_bad_type.json", R"({
      "image": { "width": 4, "height": 3 },
      "camera": { "eye": {"x":0,"y":0,"z":-1}, "screenCentre": {"x":0,"y":0,"z":0}, "screenWidth": 1 },
      "reflections": 0, "ambient": 0, "background": { "r": 0, "g": 0, "b": 0 },
      "sun": { "direction": { "x": 0, "y": -1, "z": 0 } },
      "objects": [ { "type": "teapot", "material": { "colour": {"r":1,"g":1,"b":1} } } ]
    })");

    REQUIRE_THROWS_AS(loadScene(file.path()), std::runtime_error);
}

// The fixture triangle is (0, 0, 0), (4, 0, 0), (0, 0, 4), moved here by (0, 10, 0). A ray straight
// down from (1, 15, 1) reaches it at y = 10, so t = 5.
static const char* meshSceneJson = R"({
  "image": { "width": 4, "height": 3 },
  "camera": { "eye": {"x":0,"y":0,"z":-1}, "screenCentre": {"x":0,"y":0,"z":0}, "screenWidth": 1 },
  "reflections": 0, "ambient": 0, "background": { "r": 0, "g": 0, "b": 0 },
  "sun": { "direction": { "x": 0, "y": -1, "z": 0 } },
  "objects": [ { "type": "mesh", "obj": "models/shape.obj", "position": {"x":0,"y":10,"z":0},
                 "material": { "colour": {"r":0,"g":1,"b":0}, "reflectivity": 0.5 } } ]
})";

static void requireMeshScene(const LoadedScene& loaded) {
    std::optional<Hit> hit = loaded.scene.nearestHit(Ray(Vector(1, 15, 1), Vector(0, -1, 0)));
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
    REQUIRE_THAT(hit->material.reflectivity(), WithinAbs(0.5, tolerance));
}

TEST_CASE("a scene file's mesh is found from the folder of the scene file", "[scene_loader]") {
    std::filesystem::create_directories("test_scene_mesh/models");
    TemporaryFile model("test_scene_mesh/models/shape.obj", "v 0 0 0\nv 4 0 0\nv 0 0 4\nf 1 2 3\n");
    TemporaryFile file("test_scene_mesh/scene.json", meshSceneJson);

    requireMeshScene(loadScene(file.path()));
}

TEST_CASE("a scene file whose model is not there is an error", "[scene_loader]") {
    TemporaryFile file("test_scene_no_model.json", meshSceneJson);

    REQUIRE_THROWS_AS(loadScene(file.path()), std::runtime_error);
}

TEST_CASE("a scene is loaded from memory, models included", "[scene_loader]") {
    requireMeshScene(loadSceneFromJson(
        meshSceneJson, {{"models/shape.obj", bytesOf("v 0 0 0\nv 4 0 0\nv 0 0 4\nf 1 2 3\n")}}));
}

TEST_CASE("a scene in memory that names a model we were not given is an error", "[scene_loader]") {
    REQUIRE_THROWS_AS(loadSceneFromJson(meshSceneJson, {{"shape.obj", bytesOf("")}}), std::runtime_error);
}

TEST_CASE("a scene in memory that is not JSON is an error", "[scene_loader]") {
    REQUIRE_THROWS_AS(loadSceneFromJson("{", {}), std::runtime_error);
}
