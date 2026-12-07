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

static std::array<double, 3> components(const Json& value, const std::string& field) {
    if (!value.is_array() || value.size() != 3) {
        throw std::runtime_error(field + " must contain three numbers");
    }
    return {number(value[0], field), number(value[1], field), number(value[2], field)};
}

static Vector vectorFromJson(const Json& value, const std::string& field) {
    const auto xyz = components(value, field);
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
    const auto rgb = components(value, field);
    return Colour(rgb[0], rgb[1], rgb[2]);
}

static Material materialFromJson(const Json& data) {
    const double reflectivity = data.contains("reflectivity")
        ? number(data.at("reflectivity"), "material.reflectivity")
        : 0.0;
    return Material(colourFromJson(data.at("colour"), "material.colour"), reflectivity);
}

static std::unique_ptr<Shape> shapeFromJson(const Json& data,
                                           const std::filesystem::path& directory) {
    const std::string type = data.at("type").get<std::string>();
    const Material material = materialFromJson(data.at("material"));
    if (type == "sphere") {
        return std::make_unique<Sphere>(
            vectorFromJson(data.at("centre"), "sphere.centre"),
            positiveNumber(data.at("radius"), "sphere.radius"), material);
    }
    if (type == "plane") {
        return std::make_unique<Plane>(
            vectorFromJson(data.at("point"), "plane.point"),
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
        const std::string path = data.at("path").get<std::string>();
        if (path.empty()) {
            throw std::runtime_error("mesh.path must not be empty");
        }
        return std::make_unique<TriangleMesh>(loadObj((directory / path).string(), material));
    }
    throw std::runtime_error("Unknown shape type '" + type + "'");
}

SceneSetup loadScene(std::istream& input, const std::filesystem::path& directory) {
    try {
        const Json data = Json::parse(input);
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
        Scene scene(directionFromJson(data.at("toLight"), "toLight"), background);
        const Json& shapes = data.at("shapes");
        if (!shapes.is_array()) {
            throw std::runtime_error("shapes must be an array");
        }
        for (const Json& shape : shapes) {
            scene.add(shapeFromJson(shape, directory));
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
