#pragma once

#include "geometry/triangle_mesh.h"
#include "material/material.h"
#include "math/vector.h"

#include <iosfwd>
#include <string>

TriangleMesh loadObj(std::istream& input, const Material& material,
                     const Vector& position = Vector(0, 0, 0));
TriangleMesh loadObj(const std::string& path, const Material& material,
                     const Vector& position = Vector(0, 0, 0));
