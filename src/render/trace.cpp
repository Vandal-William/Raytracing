#include "render/trace.h"

#include <optional>

#include "geometry/hit.h"

namespace {
// Pushes a new ray's origin off the surface, along the normal, so it doesn't immediately
// re-hit the same surface through its own floating-point rounding.
constexpr double kEpsilon = 1e-6;
}  // namespace

Colour trace(const Ray& ray, const Scene& scene, int depth) {
    std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.background();
    }

    // A surface already facing away from the light gets no direct light regardless of
    // what's around it: skip the shadow ray, which would otherwise have to cross the
    // surface's own far side to reach a light behind it, and could re-hit it by mistake.
    bool facesLight = hit->normal.dot(scene.toLight()) > 0.0;
    bool inShadow = false;
    if (facesLight) {
        Vector shadowOrigin = hit->point + kEpsilon * hit->normal;
        Ray shadowRay(shadowOrigin, scene.toLight());
        inShadow = scene.nearestHit(shadowRay).has_value();
    }

    Colour shaded = inShadow ? scene.ambient() * hit->material.colour()
                              : hit->material.shade(hit->normal, scene.toLight());

    double reflectivity = hit->material.reflectivity();
    if (reflectivity <= 0.0) {
        return shaded;
    }
    if (depth >= scene.maxReflections()) {
        return scene.background();
    }

    Vector reflectedDirection = ray.direction() - 2.0 * ray.direction().dot(hit->normal) * hit->normal;
    Vector reflectedOrigin = hit->point + kEpsilon * hit->normal;
    Colour reflected = trace(Ray(reflectedOrigin, reflectedDirection), scene, depth + 1);

    return Colour((1.0 - reflectivity) * shaded.r() + reflectivity * reflected.r(),
                   (1.0 - reflectivity) * shaded.g() + reflectivity * reflected.g(),
                   (1.0 - reflectivity) * shaded.b() + reflectivity * reflected.b());
}
