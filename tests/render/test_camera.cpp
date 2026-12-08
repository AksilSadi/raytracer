#include "geometry/sphere.h"
#include "material/material.h"
#include "render/camera.h"
#include "scene/scene.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <memory>
#include <string>
#include <vector>

TEST_CASE("camera creates a ray through the centre of its screen") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 2);
    const Ray ray = camera.rayThroughPixel(0, 0, 1, 1);

    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(0, 0, 1));
}

TEST_CASE("camera creates a ray with a three four five direction") {
    const Camera camera(Vector(1, 2, -1), Vector(4, 6, -1), 2);
    const Ray ray = camera.rayThroughPixel(0, 0, 1, 1);

    requireVectorsEqual(ray.origin(), Vector(1, 2, -1));
    requireVectorsEqual(ray.direction(), Vector(3, 4, 0));
}

TEST_CASE("camera creates a ray through the centre pixel") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5);
    const Ray ray = camera.rayThroughPixel(2, 1, 5, 3);

    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(0, 0, 1));
}

TEST_CASE("camera creates a ray through the top-right pixel") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5);
    const Ray ray = camera.rayThroughPixel(4, 0, 5, 3);

    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(2, 1, 1));
}

TEST_CASE("camera creates a ray through the bottom-left pixel") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5);
    const Ray ray = camera.rayThroughPixel(0, 2, 5, 3);

    requireVectorsEqual(ray.origin(), Vector(0, 0, -1));
    requireVectorsEqual(ray.direction(), Vector(-2, -1, 1));
}

TEST_CASE("camera renders a red sphere as a shaded plus") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 5);
    Scene scene(Vector(0, 0, -1));
    scene.add(std::make_unique<Sphere>(Vector(0, 0, 6), 5, Material(Colour(1, 0, 0))));
    const Image image = camera.render(scene, 5, 3);

    CHECK(image.width() == 5);
    CHECK(image.height() == 3);

    const std::vector<std::string> expected = {
        "..#..",
        ".#O#.",
        "..#..",
    };
    for (int row = 0; row < 3; ++row) {
        for (int column = 0; column < 5; ++column) {
            double red = 0.0;
            if (expected[row][column] == 'O') {
                red = 1.0;
            } else if (expected[row][column] == '#') {
                red = 0.8;
            }
            requireColoursEqual(image.pixel(column, row), Colour(red, 0, 0));
        }
    }
}

TEST_CASE("four camera tiles reproduce the complete image") {
    const Camera camera(Vector(0, 0, -1), Vector(0, 0, 0), 1);
    Scene scene(Vector(0, 0, -1), Colour(0.1, 0.2, 0.3));
    scene.add(std::make_unique<Sphere>(
        Vector(-0.4, 0, 4), 1, Material(Colour(1, 0, 0))));
    scene.add(std::make_unique<Sphere>(
        Vector(0.4, 0, 4), 1, Material(Colour(0, 1, 0))));
    const Image complete = camera.render(scene, 8, 6);
    Image assembled(8, 6);

    CHECK(complete.pixel(3, 2).r() > complete.pixel(3, 2).g());
    CHECK(complete.pixel(4, 2).g() > complete.pixel(4, 2).r());

    for (int tileY = 0; tileY < 6; tileY += 3) {
        for (int tileX = 0; tileX < 8; tileX += 4) {
            const Image tile = camera.renderTile(scene, 8, 6, tileX, tileY, 4, 3);
            CHECK(tile.width() == 4);
            CHECK(tile.height() == 3);
            for (int row = 0; row < tile.height(); ++row) {
                for (int column = 0; column < tile.width(); ++column) {
                    assembled.setPixel(tileX + column, tileY + row, tile.pixel(column, row));
                }
            }
        }
    }

    for (int row = 0; row < 6; ++row) {
        for (int column = 0; column < 8; ++column) {
            requireColoursEqual(assembled.pixel(column, row), complete.pixel(column, row));
        }
    }
}
