#include "render/trace.h"

#include <optional>

#include "geometry/hit.h"

Colour trace(const Ray& ray, const Scene& scene) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }
    return hit->material.shade(hit->normal, scene.toLight());
}
