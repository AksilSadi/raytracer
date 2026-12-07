#include "input/scene_loader.h"

#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "geometry/triangle_mesh.h"
#include "input/obj_loader.h"
#include "material/material.h"

#include <nlohmann/json.hpp>

#include <array>
#include <cmath>
#include <fstream>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

using Json = nlohmann::json;

static double number(const Json& value, const std::string& field) {
    if (!value.is_number()) {
        throw std::runtime_error(field + " must be a number");
    }
    const double result = value.get<double>();
    if (!std::isfinite(result)) {
        throw std::runtime_error(field + " must be finite");
    }
    return result;
}

static double positiveNumber(const Json& value, const std::string& field) {
    const double result = number(value, field);
    if (result <= 0.0) {
        throw std::runtime_error(field + " must be positive");
    }
    return result;
}

static int imageDimension(const Json& value, const std::string& field) {
    const double result = number(value, field);
    if (!value.is_number_integer() || result < 1 || result > std::numeric_limits<int>::max()) {
        throw std::runtime_error(field + " must be a positive integer in range");
    }
    return static_cast<int>(result);
}

static std::array<double, 3> vectorComponents(const Json& value, const std::string& field) {
    if (value.is_array() && value.size() == 3) {
        return {number(value[0], field), number(value[1], field), number(value[2], field)};
    }
    if (value.is_object() && value.contains("x") && value.contains("y") && value.contains("z")) {
        return {number(value.at("x"), field), number(value.at("y"), field),
                number(value.at("z"), field)};
    }
    throw std::runtime_error(field + " must contain three numbers");
}

static std::array<double, 3> colourComponents(const Json& value, const std::string& field) {
    if (value.is_array() && value.size() == 3) {
        return {number(value[0], field), number(value[1], field), number(value[2], field)};
    }
    if (value.is_object() && value.contains("r") && value.contains("g") && value.contains("b")) {
        return {number(value.at("r"), field), number(value.at("g"), field),
                number(value.at("b"), field)};
    }
    throw std::runtime_error(field + " must contain three numbers");
}

static Vector vectorFromJson(const Json& value, const std::string& field) {
    const auto xyz = vectorComponents(value, field);
    return Vector(xyz[0], xyz[1], xyz[2]);
}

static Vector directionFromJson(const Json& value, const std::string& field) {
    const Vector direction = vectorFromJson(value, field);
    const double length = direction.length();
    if (length == 0.0 || !std::isfinite(length)) {
        throw std::runtime_error(field + " must be nonzero and have finite length");
    }
    return direction;
}

static Colour colourFromJson(const Json& value, const std::string& field) {
    const auto rgb = colourComponents(value, field);
    return Colour(rgb[0], rgb[1], rgb[2]);
}

static Material materialFromJson(const Json& data) {
    const double reflectivity = data.contains("reflectivity")
        ? number(data.at("reflectivity"), "material.reflectivity")
        : 0.0;
    return Material(colourFromJson(data.at("colour"), "material.colour"), reflectivity);
}

static int reflectionCount(const Json& value) {
    const double result = number(value, "reflections");
    if ((!value.is_number_integer() && !value.is_number_unsigned()) || result < 0 ||
        result > std::numeric_limits<int>::max()) {
        throw std::runtime_error("reflections must be a non-negative integer in range");
    }
    return static_cast<int>(result);
}

static double ambientLevel(const Json& value) {
    const double result = number(value, "ambient");
    if (result < 0.0 || result > 1.0) {
        throw std::runtime_error("ambient must be between zero and one");
    }
    return result;
}

static std::unique_ptr<Shape> shapeFromJson(const Json& data,
                                           const std::filesystem::path& directory,
                                           bool clientFormat) {
    const std::string type = data.at("type").get<std::string>();
    const Material material = materialFromJson(data.at("material"));
    if (type == "sphere") {
        const char* positionField = clientFormat ? "position" : "centre";
        const char* field = clientFormat ? "sphere.position" : "sphere.centre";
        return std::make_unique<Sphere>(
            vectorFromJson(data.at(positionField), field),
            positiveNumber(data.at("radius"), "sphere.radius"), material);
    }
    if (type == "plane") {
        const char* positionField = clientFormat ? "position" : "point";
        const char* field = clientFormat ? "plane.position" : "plane.point";
        return std::make_unique<Plane>(
            vectorFromJson(data.at(positionField), field),
            directionFromJson(data.at("normal"), "plane.normal"), material);
    }
    if (type == "triangle") {
        const Json& vertices = data.at("vertices");
        if (!vertices.is_array() || vertices.size() != 3) {
            throw std::runtime_error("triangle.vertices must contain three points");
        }
        return std::make_unique<Triangle>(
            vectorFromJson(vertices[0], "triangle.vertices[0]"),
            vectorFromJson(vertices[1], "triangle.vertices[1]"),
            vectorFromJson(vertices[2], "triangle.vertices[2]"), material);
    }
    if (type == "mesh") {
        const char* pathField = clientFormat ? "obj" : "path";
        const std::string path = data.at(pathField).get<std::string>();
        if (path.empty()) {
            throw std::runtime_error(clientFormat ? "mesh.obj must not be empty"
                                                  : "mesh.path must not be empty");
        }
        const Vector position = clientFormat
            ? vectorFromJson(data.at("position"), "mesh.position")
            : Vector(0, 0, 0);
        return std::make_unique<TriangleMesh>(
            loadObj((directory / path).string(), material, position));
    }
    throw std::runtime_error("Unknown shape type '" + type + "'");
}

SceneSetup loadScene(std::istream& input, const std::filesystem::path& directory) {
    try {
        const Json data = Json::parse(input);
        const bool clientFormat = data.contains("objects");
        const Json& cameraData = data.at("camera");
        const Camera camera(
            vectorFromJson(cameraData.at("eye"), "camera.eye"),
            vectorFromJson(cameraData.at("screenCentre"), "camera.screenCentre"),
            positiveNumber(cameraData.at("screenWidth"), "camera.screenWidth"));

        const Json& image = data.at("image");
        const int width = imageDimension(image.at("width"), "image.width");
        const int height = imageDimension(image.at("height"), "image.height");
        if (width > std::numeric_limits<int>::max() / height) {
            throw std::runtime_error("Image pixel count is too large");
        }

        const Colour background = data.contains("background")
            ? colourFromJson(data.at("background"), "background")
            : Colour(0, 0, 0);
        const Vector toLight = clientFormat
            ? -1.0 * directionFromJson(data.at("sun").at("direction"), "sun.direction")
            : directionFromJson(data.at("toLight"), "toLight");
        const double ambient = data.contains("ambient")
            ? ambientLevel(data.at("ambient"))
            : 0.0;
        const int reflections = data.contains("reflections")
            ? reflectionCount(data.at("reflections"))
            : 5;
        Scene scene(toLight, background, ambient, reflections);
        const Json& shapes = data.at(clientFormat ? "objects" : "shapes");
        if (!shapes.is_array()) {
            throw std::runtime_error(clientFormat
                ? "objects must be an array"
                : "shapes must be an array");
        }
        for (const Json& shape : shapes) {
            scene.add(shapeFromJson(shape, directory, clientFormat));
        }
        return {camera, std::move(scene), width, height};
    } catch (const Json::parse_error& error) {
        throw std::runtime_error(std::string("Invalid scene JSON: ") + error.what());
    } catch (const Json::exception& error) {
        throw std::runtime_error(std::string("Invalid scene data: ") + error.what());
    }
}

SceneSetup loadScene(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open scene file: " + path.string());
    }
    try {
        return loadScene(input, path.parent_path());
    } catch (const std::exception& error) {
        throw std::runtime_error(path.string() + ": " + error.what());
    }
}
