#pragma once

#include "geometry/triangle_mesh.h"
#include "material/material.h"

#include <iosfwd>
#include <string>

TriangleMesh loadObj(std::istream& input, const Material& material);
TriangleMesh loadObj(const std::string& path, const Material& material);
