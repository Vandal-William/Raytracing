#pragma once

#include <optional>

#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "material/material.h"
#include "math/vector.h"

class Triangle : public Shape {
  public:
    Triangle(const Vector& a, const Vector& b, const Vector& c, const Material& material);

    std::optional<Hit> hit(const Ray& ray) const override;

  private:
    Vector _a;
    Vector _b;
    Vector _c;
    Vector _normal;
    Material _material;
};
