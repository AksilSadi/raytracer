#include "geometry/plane.h"
#include "geometry/sphere.h"
#include "geometry/triangle.h"
#include "material/material.h"
#include "render/trace.h"
#include "scene/scene.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <cmath>
#include <memory>

TEST_CASE("trace returns full colour when the hit faces the sun") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));

    const Colour pixel = trace(ray, scene);

    requireColoursEqual(pixel, Colour(1, 0, 0));
}

TEST_CASE("trace shades a centred sphere lit at an angle") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(0.6, 0, -0.8));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 9), 5, Material(Colour(1, 0, 0))));

    const Colour pixel = trace(ray, scene);

    requireColoursEqual(pixel, Colour(0.8, 0, 0));
}

TEST_CASE("trace shades an off-centre sphere lit from behind the camera") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(3, 0, 9), 5, Material(Colour(1, 0, 0))));

    const Colour pixel = trace(ray, scene);

    requireColoursEqual(pixel, Colour(0.8, 0, 0));
}

TEST_CASE("trace returns black when the ray misses") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(6, 0, 9), 5, Material(Colour(1, 0, 0))));

    const Colour pixel = trace(ray, scene);

    requireColoursEqual(pixel, Colour(0, 0, 0));
}

TEST_CASE("a camera ray that misses sees the scene's sky colour") {
    const Colour sky(0.25, 0.5, 0.875);
    const Scene scene(Vector(0, 0, -1), sky);
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), sky);
}

TEST_CASE("a mirror reflects the scene's sky when its reflected ray misses") {
    const Colour sky(0.25, 0.5, 0.875);
    Scene scene(Vector(0, 0, -1), sky);
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 0, -1), Material(Colour(1, 1, 1), 1.0)));
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(1.25, 1.5, 1.875));
}

TEST_CASE("a scene can disable reflections") {
    const Colour sky(0.25, 0.5, 0.875);
    Scene scene(Vector(0, 0, -1), sky, 0.0, 0);
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 0, -1), Material(Colour(1, 1, 1), 1.0)));
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));

    requireColoursEqual(trace(ray, scene), Colour(1, 1, 1));
}

TEST_CASE("a tilted mirror reflects a ray towards another surface") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 2));
    Scene scene(Vector(-1, 0, -2));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(-1, 0, 1), Material(Colour(0, 0, 1), 1.0)));
    scene.add(std::make_unique<Plane>(
        Vector(2, 0, 0), Vector(-1, 0, -2), Material(Colour(1, 0, 0))));

    // The mirror turns the camera ray from +z to +x, towards the red plane.
    requireColoursEqual(trace(ray, scene), Colour(1, 0, 0));
}

TEST_CASE("a partly reflective surface blends its diffuse and reflected colours") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(-1, 0, -2));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(1, 0, -1), Material(Colour(0, 0, 1), 0.25)));
    scene.add(std::make_unique<Plane>(
        Vector(2, 0, 0), Vector(-1, 0, 0), Material(Colour(1, 0, 0))));

    // The blue diffuse colour is no longer scaled by reflectivity.
    requireColoursEqual(trace(ray, scene), Colour(0.25 / std::sqrt(5.0), 0, 1 / std::sqrt(10.0)));
}

TEST_CASE("a perfect mirror reflecting empty space shows the black background") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 0, -1), Material(Colour(1, 1, 1), 1.0)));

    requireColoursEqual(trace(ray, scene), Colour(1, 1, 1));
}

TEST_CASE("rays bouncing between mirrors stop after five reflections") {
    const Ray ray(Vector(0, 0, 1), Vector(1, 0, 1));
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 2), Vector(0, 0, -1), Material(Colour(1, 1, 1), 0.5)));
    // The rear mirrors intercept bounces at x = 3, 7 and 11. Light reaches
    // the front mirror at x = 1, 5 and 9 through the gaps between them.
    for (double x = 3.0; x <= 11.0; x += 4.0) {
        scene.add(std::make_unique<Triangle>(
            Vector(x - 0.5, -0.5, 0), Vector(x + 0.5, -0.5, 0), Vector(x, 0.5, 0),
            Material(Colour(1, 1, 1), 1.0)));
    }

    // The lit plane contributes 1, 1/2, and 1/4 on its three visits.
    requireColoursEqual(trace(ray, scene), Colour(1.75, 1.75, 1.75));
}

TEST_CASE("a sphere blocks the sun from one part of a floor") {
    Scene scene(Vector(0, 1, 0));
    const Colour floorColour(0.2, 0.4, 0.6);
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 1, 0), Material(floorColour)));
    scene.add(std::make_unique<Sphere>(
        Vector(0, 2, 0), 0.5, Material(Colour(1, 0, 0))));

    // Both camera rays reach the floor. Only the sun ray at x = 0 hits the sphere.
    const Ray shadowed(Vector(0, 1, -1), Vector(0, -1, 1));
    const Ray sunlit(Vector(2, 1, -1), Vector(0, -1, 1));
    requireColoursEqual(trace(shadowed, scene), Colour(0, 0, 0));
    requireColoursEqual(trace(sunlit, scene), floorColour);
}

TEST_CASE("ambient light keeps shadowed surfaces from becoming black") {
    const Colour floorColour(0.2, 0.4, 0.6);
    Scene scene(Vector(0, -1, 0), Colour(0, 0, 0), 0.1, 0);
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(0, 1, 0), Material(floorColour)));
    const Ray ray(Vector(0, 1, -1), Vector(0, -1, 1));

    requireColoursEqual(trace(ray, scene), Colour(0.02, 0.04, 0.06));
}

TEST_CASE("a shadow removes direct light but keeps the reflected colour") {
    const Ray ray(Vector(0, 0, -1), Vector(0, 0, 1));
    Scene scene(Vector(-1, 0, -2));
    scene.add(std::make_unique<Plane>(
        Vector(0, 0, 0), Vector(1, 0, -1), Material(Colour(0, 0, 1), 0.5)));
    scene.add(std::make_unique<Plane>(
        Vector(2, 0, 0), Vector(-1, 0, -2), Material(Colour(1, 0, 0))));
    scene.add(std::make_unique<Sphere>(
        Vector(-1, 0, -2), 0.25, Material(Colour(1, 1, 1))));

    // The sphere shadows the blue mirror. The red plane still faces the sun.
    requireColoursEqual(trace(ray, scene), Colour(0.5, 0, 0));
}
