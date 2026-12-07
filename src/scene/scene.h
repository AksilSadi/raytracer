#pragma once

#include "colour/colour.h"
#include "geometry/hit.h"
#include "geometry/ray.h"
#include "geometry/shape.h"
#include "math/vector.h"

#include <memory>
#include <optional>
#include <vector>

class Scene {
public:
    explicit Scene(const Vector& toLight, const Colour& backgroundColour = Colour(0, 0, 0));

    Vector toLight() const;
    Colour backgroundColour() const;
    void add(std::unique_ptr<Shape> shape);
    std::optional<Hit> nearestHit(const Ray& ray) const;

private:
    Vector _toLight;
    Colour _backgroundColour;
    std::vector<std::unique_ptr<Shape>> _shapes;
};
