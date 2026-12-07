#pragma once

#include <optional>
#include <vector>

#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "geometry/triangle.h"

class Mesh : public Shape {
  public:
    explicit Mesh(std::vector<Triangle> triangles);
    std::optional<Hit> hit(const Ray& ray) const override;

  private:
    std::vector<Triangle> _triangles;
};
