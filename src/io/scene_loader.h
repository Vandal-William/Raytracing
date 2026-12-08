#pragma once

#include <string>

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
LoadedScene loadScene(const std::string& path);
