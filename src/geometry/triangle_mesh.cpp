#include "geometry/triangle_mesh.h"

#include <utility>

TriangleMesh::TriangleMesh(std::vector<Triangle> triangles)
    : _triangles(std::move(triangles)) {}

std::size_t TriangleMesh::triangleCount() const {
    return _triangles.size();
}

std::optional<Hit> TriangleMesh::hit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const Triangle& triangle : _triangles) {
        const std::optional<Hit> hit = triangle.hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}
