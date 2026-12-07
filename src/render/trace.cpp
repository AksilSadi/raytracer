#include "render/trace.h"

#include <optional>

static Ray rayFromSurface(const Hit& hit, const Vector& direction) {
    // Start just off the surface on the side the new ray travels into.
    constexpr double surfaceOffset = 1e-6;
    const double offset = direction.dot(hit.normal) >= 0.0 ? surfaceOffset : -surfaceOffset;
    return Ray(hit.point + offset * hit.normal, direction);
}

static Colour traceRay(const Ray& ray, const Scene& scene, int reflectionsRemaining) {
    const std::optional<Hit> hit = scene.nearestHit(ray);
    if (!hit) {
        return scene.backgroundColour();
    }

    const double reflectivity = hit->material.reflectivity();
    const Vector toLight = scene.toLight();
    // The sun is directional, so any forward hit along the shadow ray blocks it.
    const bool lit = hit->normal.dot(toLight) > 0.0 &&
                     !scene.nearestHit(rayFromSurface(*hit, toLight));
    const Colour direct = lit
        ? hit->material.shade(hit->normal, toLight)
        : Colour(0, 0, 0);
    const Colour diffuse = (1.0 - reflectivity) *
        (direct + scene.ambient() * hit->material.colour());
    if (reflectivity == 0.0 || reflectionsRemaining == 0) {
        return diffuse;
    }

    const Vector direction = ray.direction();
    const double normalComponent = direction.dot(hit->normal);
    const Vector reflectedDirection = direction - (2.0 * normalComponent) * hit->normal;

    const Ray reflectedRay = rayFromSurface(*hit, reflectedDirection);
    const Colour reflected = traceRay(reflectedRay, scene, reflectionsRemaining - 1);
    return diffuse + reflectivity * reflected;
}

Colour trace(const Ray& ray, const Scene& scene) {
    return traceRay(ray, scene, scene.reflections());
}
