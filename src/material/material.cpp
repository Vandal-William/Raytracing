#include "material/material.h"

#include <algorithm>

Material::Material(const Colour& colour, double reflectivity) : _colour(colour), _reflectivity(reflectivity) {}

Colour Material::colour() const { return _colour; }
double Material::reflectivity() const { return _reflectivity; }

Colour Material::shade(const Vector& normal, const Vector& toLight) const {
    double brightness = std::max(0.0, normal.dot(toLight));
    return brightness * _colour;
}
