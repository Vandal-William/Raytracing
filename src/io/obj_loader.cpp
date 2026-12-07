#include "io/obj_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

std::vector<Triangle> loadObjAsTriangles(const std::string& path,
                                          const Vector& position,
                                          const Material& material) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open OBJ file: " + path);
    }

    std::vector<Vector> vertices;
    std::vector<Triangle> triangles;
    std::string line;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            double x, y, z;
            iss >> x >> y >> z;
            vertices.emplace_back(x + position.x(), y + position.y(), z + position.z());
        } else if (prefix == "f") {
            std::vector<int> indices;
            std::string token;
            while (iss >> token) {
                int idx = std::stoi(token.substr(0, token.find('/')));
                indices.push_back(idx);
            }

            // Fan triangulation: vertex 0 is the pivot
            for (size_t i = 1; i + 1 < indices.size(); ++i) {
                triangles.emplace_back(
                    vertices[indices[0] - 1],
                    vertices[indices[i] - 1],
                    vertices[indices[i + 1] - 1],
                    material);
            }
        }
    }

    return triangles;
}
