#include "io/obj_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {

// Finds the vertex a face's token names: "i", "i/t", "i//n" or "i/t/n", where i counts from 1, or
// back from the last vertex read if it is negative.
Vector vertexOf(const std::string& token, const std::vector<Vector>& vertices) {
    int index = 0;
    try {
        index = std::stoi(token.substr(0, token.find('/')));
    } catch (const std::logic_error&) {
        throw std::runtime_error("OBJ file: \"" + token + "\" is not a vertex of a face");
    }

    int count = static_cast<int>(vertices.size());
    if (index == 0 || index > count || index < -count) {
        throw std::runtime_error("OBJ file: a face names vertex " + std::to_string(index) + ", but " +
                                 std::to_string(count) + " are read so far");
    }
    return vertices[index > 0 ? index - 1 : count + index];
}

}  // namespace

std::vector<Triangle> loadObjAsTriangles(const std::string& path,
                                          const Vector& position,
                                          const Material& material) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open OBJ file: " + path);
    }
    return loadObjAsTriangles(file, position, material);
}

std::vector<Triangle> loadObjAsTriangles(std::istream& file,
                                          const Vector& position,
                                          const Material& material) {
    std::vector<Vector> vertices;
    std::vector<Triangle> triangles;
    std::string line;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string prefix;
        iss >> prefix;

        if (prefix == "v") {
            double x, y, z;
            if (!(iss >> x >> y >> z)) {
                throw std::runtime_error("OBJ file: \"" + line + "\" is not a vertex");
            }
            vertices.emplace_back(x + position.x(), y + position.y(), z + position.z());
        } else if (prefix == "f") {
            std::vector<Vector> corners;
            std::string token;
            while (iss >> token) {
                corners.push_back(vertexOf(token, vertices));
            }
            if (corners.size() < 3) {
                throw std::runtime_error("OBJ file: a face has fewer than 3 vertices");
            }

            // Fan triangulation: vertex 0 is the pivot
            for (size_t i = 1; i + 1 < corners.size(); ++i) {
                triangles.emplace_back(corners[0], corners[i], corners[i + 1], material);
            }
        }
    }

    return triangles;
}
