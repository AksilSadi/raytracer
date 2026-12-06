#include "geometry/triangle.h"

Triangle::Triangle(const Vector& first, const Vector& second, const Vector& third,
                   const Material& material)
    : _first(first), _firstEdge(second - first), _secondEdge(third - first),
      _material(material) {}

std::optional<Hit> Triangle::hit(const Ray& ray) const {
    // Möller–Trumbore solves for t and the barycentric weights u and v.
    const Vector direction = ray.direction();
    const Vector crossedDirection = direction.cross(_secondEdge);
    const double determinant = _firstEdge.dot(crossedDirection);
    if (determinant == 0.0) {
        return std::nullopt;
    }

    const Vector offset = ray.origin() - _first;
    const double u = offset.dot(crossedDirection) / determinant;
    if (u < 0.0 || u > 1.0) {
        return std::nullopt;
    }

    const Vector crossedOffset = offset.cross(_firstEdge);
    const double v = direction.dot(crossedOffset) / determinant;
    if (v < 0.0 || u + v > 1.0) {
        return std::nullopt;
    }

    const double t = _secondEdge.dot(crossedOffset) / determinant;
    if (t <= 0.0) {
        return std::nullopt;
    }

    const Vector normal = _firstEdge.cross(_secondEdge).normalised();
    return Hit{t, ray.at(t), normal, _material};
}
