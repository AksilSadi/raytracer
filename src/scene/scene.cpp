#include "scene/scene.h"

#include <stdexcept>
#include <utility>

Scene::Scene(const Vector& toLight, const Colour& backgroundColour, double ambient,
             int reflections)
    : _toLight(toLight.normalised()), _backgroundColour(backgroundColour),
      _ambient(ambient), _reflections(reflections) {
    if (!(0.0 <= ambient && ambient <= 1.0)) {
        throw std::invalid_argument("Scene ambient must be between zero and one");
    }
    if (reflections < 0) {
        throw std::invalid_argument("Scene reflections must not be negative");
    }
}

Vector Scene::toLight() const {
    return _toLight;
}

Colour Scene::backgroundColour() const {
    return _backgroundColour;
}

double Scene::ambient() const {
    return _ambient;
}

int Scene::reflections() const {
    return _reflections;
}

void Scene::add(std::unique_ptr<Shape> shape) {
    _shapes.push_back(std::move(shape));
}

std::optional<Hit> Scene::nearestHit(const Ray& ray) const {
    std::optional<Hit> nearest;
    for (const std::unique_ptr<Shape>& shape : _shapes) {
        const std::optional<Hit> hit = shape->hit(ray);
        if (hit && (!nearest || hit->t < nearest->t)) {
            nearest = hit;
        }
    }
    return nearest;
}
