#include "io/scene_loader.h"

#include <nlohmann/json.hpp>

#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include "colour/colour.h"
#include "geometry/mesh.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "io/obj_loader.h"
#include "material/material.h"
#include "math/vector.h"

namespace {

using Json = nlohmann::json;

// Finds the model an "obj" string names, on the disk or in memory, and loads it.
using LoadModel = std::function<std::vector<Triangle>(const std::string& obj, const Vector& position,
                                                      const Material& material)>;

// Every field the client documents is required, so a typo is an error that names the field rather
// than a scene that quietly renders differently.
const Json& field(const Json& object, const std::string& name, const std::string& where) {
    if (!object.is_object() || !object.contains(name)) {
        throw std::runtime_error("scene file: " + where + " has no \"" + name + "\"");
    }
    return object.at(name);
}

double number(const Json& object, const std::string& name, const std::string& where) {
    const Json& value = field(object, name, where);
    if (!value.is_number()) {
        throw std::runtime_error("scene file: " + where + "." + name + " is not a number");
    }
    return value.get<double>();
}

Vector vector(const Json& object, const std::string& name, const std::string& where) {
    const Json& value = field(object, name, where);
    const std::string here = where + "." + name;
    return Vector(number(value, "x", here), number(value, "y", here), number(value, "z", here));
}

Colour colour(const Json& object, const std::string& name, const std::string& where) {
    const Json& value = field(object, name, where);
    const std::string here = where + "." + name;
    return Colour(number(value, "r", here), number(value, "g", here), number(value, "b", here));
}

Material material(const Json& object, const std::string& where) {
    const Json& value = field(object, "material", where);
    const std::string here = where + ".material";

    Colour materialColour = colour(value, "colour", here);
    double reflectivity = number(value, "reflectivity", here);

    return Material(materialColour, reflectivity);
}

std::string string(const Json& object, const std::string& name, const std::string& where) {
    const Json& value = field(object, name, where);
    if (!value.is_string()) {
        throw std::runtime_error("scene file: " + where + "." + name + " is not a string");
    }
    return value.get<std::string>();
}

std::unique_ptr<Shape> shape(const Json& object, const std::string& where, const LoadModel& loadModel) {
    const std::string type = string(object, "type", where);

    if (type == "sphere") {
        return std::make_unique<Sphere>(vector(object, "position", where),
                                        number(object, "radius", where), material(object, where));
    }
    if (type == "plane") {
        return std::make_unique<Plane>(vector(object, "position", where),
                                       vector(object, "normal", where), material(object, where));
    }
    if (type == "mesh") {
        return std::make_unique<Mesh>(loadModel(string(object, "obj", where),
                                                vector(object, "position", where),
                                                material(object, where)));
    }
    throw std::runtime_error("scene file: " + where + ".type \"" + type + "\" is not a type we know");
}

LoadedScene buildScene(const Json& data, const LoadModel& loadModel) {
    const Json& imageData = field(data, "image", "the scene");
    int width = static_cast<int>(number(imageData, "width", "image"));
    int height = static_cast<int>(number(imageData, "height", "image"));

    const Json& cameraData = field(data, "camera", "the scene");
    Camera camera(vector(cameraData, "eye", "camera"), vector(cameraData, "screenCentre", "camera"),
                  number(cameraData, "screenWidth", "camera"));

    // "sun.direction" is the way the sunlight travels. Scene wants the way towards the light, which
    // is its negative; using it unchanged would light every surface from the wrong side.
    Vector sunDirection = vector(field(data, "sun", "the scene"), "direction", "sun");
    Vector toLight = (-1.0 * sunDirection).normalised();

    Colour background = colour(data, "background", "the scene");
    double ambient = number(data, "ambient", "the scene");
    int maxReflections = static_cast<int>(number(data, "reflections", "the scene"));

    Scene scene(toLight, background, ambient, maxReflections);

    const Json& objects = field(data, "objects", "the scene");
    if (!objects.is_array()) {
        throw std::runtime_error("scene file: \"objects\" is not an array");
    }
    for (std::size_t index = 0; index < objects.size(); ++index) {
        scene.add(shape(objects[index], "objects[" + std::to_string(index) + "]", loadModel));
    }

    return LoadedScene{camera, std::move(scene), width, height};
}

}  // namespace

LoadedScene loadScene(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("scene file: cannot open \"" + path + "\"");
    }

    Json data;
    try {
        data = Json::parse(file);
    } catch (const Json::parse_error& error) {
        throw std::runtime_error("scene file \"" + path + "\" is not valid JSON: " + error.what());
    }

    const std::filesystem::path folder = std::filesystem::path(path).parent_path();
    return buildScene(data, [&](const std::string& obj, const Vector& position, const Material& material) {
        return loadObjAsTriangles((folder / obj).string(), position, material);
    });
}

LoadedScene loadSceneFromJson(const std::string& json,
                              const std::map<std::string, std::vector<std::byte>>& models) {
    Json data;
    try {
        data = Json::parse(json);
    } catch (const Json::parse_error& error) {
        throw std::runtime_error(std::string("the scene is not valid JSON: ") + error.what());
    }

    return buildScene(data, [&](const std::string& obj, const Vector& position, const Material& material) {
        auto model = models.find(obj);
        if (model == models.end()) {
            throw std::runtime_error("scene: the model \"" + obj + "\" is missing");
        }
        const std::vector<std::byte>& bytes = model->second;
        std::istringstream stream(std::string(reinterpret_cast<const char*>(bytes.data()), bytes.size()));
        return loadObjAsTriangles(stream, position, material);
    });
}
