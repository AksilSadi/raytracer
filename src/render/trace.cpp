#include "render/trace.h"

#include <optional>

static Colour traceRay(const Ray& ray, const Scene& scene, int reflectionsRemaining) {
    const std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return Colour(0, 0, 0);
    }

    const double reflectivity = hit->material.reflectivity();
    const Colour diffuse = (1.0 - reflectivity) * hit->material.shade(hit->normal, scene.toLight());
    if (reflectivity == 0.0 || reflectionsRemaining == 0) {
        return diffuse;
    }

    const Vector direction = ray.direction();
    const double normalComponent = direction.dot(hit->normal);
    const Vector reflectedDirection = direction - (2.0 * normalComponent) * hit->normal;

    // Start just off the surface on the side the reflected ray travels into.
    constexpr double surfaceOffset = 1e-6;
    const double offset = normalComponent <= 0.0 ? surfaceOffset : -surfaceOffset;
    const Ray reflectedRay(hit->point + offset * hit->normal, reflectedDirection);
    const Colour reflected = traceRay(reflectedRay, scene, reflectionsRemaining - 1);
    return diffuse + reflectivity * reflected;
}

Colour trace(const Ray& ray, const Scene& scene) {
    constexpr int maxReflections = 5;
    return traceRay(ray, scene, maxReflections);
}
