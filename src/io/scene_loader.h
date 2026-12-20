#pragma once

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include "render/camera.h"
#include "scene/scene.h"

// Everything a scene file says: what to render, and how big to render it.
struct LoadedScene {
    Camera camera;
    Scene scene;
    int imageWidth;
    int imageHeight;
};

// Reads a scene file in the client's JSON format.
// Throws std::runtime_error if the file is missing, is not JSON, lacks a field, or names an object
// type we don't know: a scene we can't read is an error, not a different picture.
// A mesh's "obj" is looked up from the folder that holds the scene file.
LoadedScene loadScene(const std::string& path);

// The same for a scene that is not on this machine's disk: json is the content of the scene file,
// and models holds the bytes of each OBJ file, under the exact "obj" string that names it.
LoadedScene loadSceneFromJson(const std::string& json,
                              const std::map<std::string, std::vector<std::byte>>& models);
