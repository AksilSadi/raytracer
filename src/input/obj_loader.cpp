#include "input/obj_loader.h"

#include <cctype>
#include <cmath>
#include <cstddef>
#include <fstream>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <utility>
#include <vector>

static std::runtime_error objError(std::size_t lineNumber, const std::string& message) {
    return std::runtime_error("OBJ line " + std::to_string(lineNumber) + ": " + message);
}

static Vector readVertex(std::istringstream& record, std::size_t lineNumber,
                         const Vector& position) {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    const bool coordinatesRead = static_cast<bool>(record >> x >> y >> z);
    const int next = record.peek();
    if (!coordinatesRead || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) ||
        (next != std::char_traits<char>::eof() && !std::isspace(next))) {
        throw objError(lineNumber, "expected three finite vertex coordinates");
    }
    return Vector(x, y, z) + position;
}

static std::size_t positionIndex(const std::string& corner, std::size_t vertexCount,
                                 std::size_t lineNumber) {
    // The part before the first slash names the position in every face format.
    std::istringstream reference(corner.substr(0, corner.find('/')));
    reference.imbue(std::locale::classic());
    std::ptrdiff_t objIndex = 0;
    if (!(reference >> objIndex) || !reference.eof() || objIndex == 0) {
        throw objError(lineNumber, "invalid vertex index");
    }

    const auto count = static_cast<std::ptrdiff_t>(vertexCount);
    const std::ptrdiff_t index = objIndex > 0 ? objIndex - 1 : count + objIndex;
    if (index < 0 || index >= count) {
        throw objError(lineNumber, "vertex index out of range");
    }
    return static_cast<std::size_t>(index);
}

static void readFace(std::istringstream& record, const std::vector<Vector>& vertices,
                     const Material& material, std::size_t lineNumber,
                     std::vector<Triangle>& triangles) {
    std::vector<std::size_t> indices;
    std::string corner;
    while (record >> corner) {
        indices.push_back(positionIndex(corner, vertices.size(), lineNumber));
    }
    if (indices.size() < 3) {
        throw objError(lineNumber, "expected at least three face vertices");
    }
    for (std::size_t index = 1; index + 1 < indices.size(); ++index) {
        triangles.emplace_back(vertices[indices[0]], vertices[indices[index]],
                               vertices[indices[index + 1]], material);
    }
}

TriangleMesh loadObj(std::istream& input, const Material& material, const Vector& position) {
    std::vector<Vector> vertices;
    std::vector<Triangle> triangles;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream record(line.substr(0, line.find('#')));
        record.imbue(std::locale::classic());
        std::string kind;
        record >> kind;
        if (kind == "v") {
            vertices.push_back(readVertex(record, lineNumber, position));
        } else if (kind == "f") {
            readFace(record, vertices, material, lineNumber, triangles);
        }
    }
    if (input.bad() || !input.eof()) {
        throw std::runtime_error("Could not read OBJ data");
    }
    if (triangles.empty()) {
        throw std::runtime_error("OBJ contains no triangular faces");
    }
    return TriangleMesh(std::move(triangles));
}

TriangleMesh loadObj(const std::string& path, const Material& material, const Vector& position) {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error("Could not open OBJ file: " + path);
    }
    try {
        return loadObj(input, material, position);
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(path + ": " + error.what());
    }
}
