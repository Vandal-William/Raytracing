#pragma once

#include "colour/colour.h"
#include "geometry/ray.h"
#include "scene/scene.h"

// depth counts bounces off mirrors so far; existing callers that pass none get 0.
Colour trace(const Ray& ray, const Scene& scene, int depth = 0);
