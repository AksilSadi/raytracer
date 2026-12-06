#pragma once

#include "geometry/shape.h"
#include "material/material.h"
#include "math/vector.h"

class Triangle : public Shape {
public:
    Triangle(const Vector& first, const Vector& second, const Vector& third,
             const Material& material);

    std::optional<Hit> hit(const Ray& ray) const override;

private:
    Vector _first;
    Vector _firstEdge;
    Vector _secondEdge;
    Material _material;
};
