#include "scene/scene.h"

#include <utility>

Scene::Scene(const Vector& toLight, const Colour& background, double ambient, int maxReflections)
    : _toLight(toLight.normalised()),
      _background(background),
      _ambient(ambient),
      _maxReflections(maxReflections) {}

void Scene::add(std::unique_ptr<Shape> shape) {
    _shapes.push_back(std::move(shape));
}

Vector Scene::toLight() const { return _toLight; }
Colour Scene::background() const { return _background; }
double Scene::ambient() const { return _ambient; }
int Scene::maxReflections() const { return _maxReflections; }

std::optional<Hit> Scene::nearestHit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const std::unique_ptr<Shape>& shape : _shapes) {
        std::optional<Hit> hit = shape->hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}
