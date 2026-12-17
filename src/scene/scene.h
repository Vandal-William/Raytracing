#pragma once

#include <memory>
#include <optional>
#include <vector>

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "math/vector.h"

class Scene {
  public:
    explicit Scene(const Vector& toLight, const Colour& background = Colour(0, 0, 0), double ambient = 0.0,
                    int maxReflections = 0);

    void add(std::unique_ptr<Shape> shape);

    // Points towards the light, the opposite way to the light's own direction of travel:
    // negate a scene file's incident "sun direction" before passing it here.
    Vector toLight() const;
    Colour background() const;    // seen where no shape is hit.
    double ambient() const;       // 0 = fully dark in shadow, 1 = shadows don't darken at all.
    int maxReflections() const;   // caps how many times trace() bounces off mirrors.
    std::optional<Hit> nearestHit(const Ray& ray) const;

  private:
    Vector _toLight;
    Colour _background;
    double _ambient;
    int _maxReflections;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
