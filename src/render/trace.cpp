#include "render/trace.h"

#include <optional>

#include "geometry/hit.h"

namespace {
// Pushes a new ray's origin off the surface, along the normal, so it doesn't immediately
// re-hit the same surface through its own floating-point rounding.
constexpr double kEpsilon = 1e-6;
}  // namespace

Colour trace(const Ray& ray, const Scene& scene) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }

    Vector shadowOrigin = hit->point + kEpsilon * hit->normal;
    Ray shadowRay(shadowOrigin, scene.toLight());
    bool inShadow = scene.nearestHit(shadowRay).has_value();

    if (inShadow) {
        return scene.ambient() * hit->material.colour();
    }
    return hit->material.shade(hit->normal, scene.toLight());
}
