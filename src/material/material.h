#pragma once

#include "colour/colour.h"
#include "math/vector.h"

class Material {
public:
    explicit Material(const Colour& colour, double reflectivity = 0.0);

    Colour colour() const;
    double reflectivity() const;

    // normal and toLight must be unit vectors.
    Colour shade(const Vector& normal, const Vector& toLight) const;

private:
    Colour _colour;
    double _reflectivity;
};
