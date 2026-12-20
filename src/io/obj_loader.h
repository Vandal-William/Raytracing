#pragma once

#include <istream>
#include <string>
#include <vector>

#include "geometry/triangle.h"
#include "material/material.h"
#include "math/vector.h"

std::vector<Triangle> loadObjAsTriangles(const std::string& path,
                                          const Vector& position,
                                          const Material& material);

// The same, from a model that is already in memory or in an open file.
// Both throw std::runtime_error for a vertex or a face that can't be read, or for a face that
// names a vertex which isn't there.
std::vector<Triangle> loadObjAsTriangles(std::istream& file,
                                          const Vector& position,
                                          const Material& material);
