#pragma once

#include <string>
#include <vector>

#include "geometry/triangle.h"
#include "material/material.h"
#include "math/vector.h"

std::vector<Triangle> loadObjAsTriangles(const std::string& path,
                                          const Vector& position,
                                          const Material& material);
