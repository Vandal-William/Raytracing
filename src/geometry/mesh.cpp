#include "geometry/mesh.h"

#include <utility>

Mesh::Mesh(std::vector<Triangle> triangles) : _triangles(std::move(triangles)) {}

std::optional<Hit> Mesh::hit(const Ray& ray) const {
    return std::nullopt;
}
