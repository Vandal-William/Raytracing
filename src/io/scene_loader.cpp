#include "io/scene_loader.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <memory>
#include <stdexcept>
#include <string>

#include "colour/colour.h"
#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "material/material.h"
#include "math/vector.h"

namespace {

using Json = nlohmann::json;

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

    // The client's materials carry a reflectivity, and we read it here so a missing or non-numeric
    // one is still an error. Material takes only a colour until Lot A widens its constructor to
    // Material(colour, reflectivity); passing it then is a one-argument change at this line.
    (void)number(value, "reflectivity", here);

    return Material(materialColour);
}

std::unique_ptr<Shape> shape(const Json& object, const std::string& where) {
    const Json& typeValue = field(object, "type", where);
    if (!typeValue.is_string()) {
        throw std::runtime_error("scene file: " + where + ".type is not a string");
    }
    const std::string type = typeValue.get<std::string>();

    if (type == "sphere") {
        return std::make_unique<Sphere>(vector(object, "position", where),
                                        number(object, "radius", where), material(object, where));
    }
    if (type == "plane") {
        return std::make_unique<Plane>(vector(object, "position", where),
                                       vector(object, "normal", where), material(object, where));
    }
    if (type == "mesh") {
        // Lot B owns src/io/obj_loader.h and src/geometry/mesh.h, which are not in the repository
        // yet. Until they are, we refuse a mesh rather than drop it from the scene, which would
        // render a picture missing an object with no sign that anything went wrong. The wiring is
        // then: Mesh(loadObjAsTriangles(obj, position, material)).
        throw std::runtime_error("scene file: " + where +
                                 " is a \"mesh\", which this build cannot load yet "
                                 "(waiting on src/geometry/mesh.h and src/io/obj_loader.h)");
    }
    throw std::runtime_error("scene file: " + where + ".type \"" + type + "\" is not a type we know");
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

    // Read so a missing one is an error. Scene takes only toLight until Lot A widens its constructor
    // to Scene(toLight, background, ambient, maxReflections); passing these is then a change here.
    (void)colour(data, "background", "the scene");
    (void)number(data, "ambient", "the scene");
    (void)number(data, "reflections", "the scene");

    Scene scene(toLight);

    const Json& objects = field(data, "objects", "the scene");
    if (!objects.is_array()) {
        throw std::runtime_error("scene file: \"objects\" is not an array");
    }
    for (std::size_t index = 0; index < objects.size(); ++index) {
        scene.add(shape(objects[index], "objects[" + std::to_string(index) + "]"));
    }

    return LoadedScene{camera, std::move(scene), width, height};
}
