#pragma once

#include "geometry/shape.h"
#include "geometry/triangle.h"

#include <cstddef>
#include <vector>

class TriangleMesh : public Shape {
public:
    explicit TriangleMesh(std::vector<Triangle> triangles);

    std::size_t triangleCount() const;
    std::optional<Hit> hit(const Ray& ray) const override;

private:
    std::vector<Triangle> _triangles;
};
