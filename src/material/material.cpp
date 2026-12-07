#include "material/material.h"

#include <algorithm>
#include <stdexcept>

Material::Material(const Colour& colour, double reflectivity)
    : _colour(colour), _reflectivity(reflectivity) {
    if (!(0.0 <= reflectivity && reflectivity <= 1.0)) {
        throw std::invalid_argument("Material reflectivity must be between zero and one");
    }
}

Colour Material::colour() const {
    return _colour;
}

double Material::reflectivity() const {
    return _reflectivity;
}

Colour Material::shade(const Vector& normal, const Vector& toLight) const {
    const double brightness = std::max(0.0, normal.dot(toLight));
    return brightness * _colour;
}
