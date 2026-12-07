#include "geometry/mesh.h"

#include <utility>

Mesh::Mesh(std::vector<Triangle> triangles) : _triangles(std::move(triangles)) {}

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const Triangle& triangle : _triangles) {
        std::optional<Hit> h = triangle.hit(ray);
        if (h && (!nearest || h->t < nearest->t)) {
            nearest = h;
        }
    }
    return nearest;
}
