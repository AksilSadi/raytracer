#include "geometry/triangle.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <optional>

TEST_CASE("a triangle hit returns the ray parameter, point, unit normal and material") {
    const Triangle triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                            Material(Colour(0, 1, 0)));
    const Ray ray(Vector(1, 1, -1), Vector(0, 0, 2));
    const std::optional<Hit> hit = triangle.hit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, Catch::Matchers::WithinAbs(2.5, tolerance));
    requireVectorsEqual(hit->point, Vector(1, 1, 4));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a ray through the triangle's plane can miss its corners") {
    const Triangle triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                            Material(Colour(0, 1, 0)));

    SECTION("beyond the diagonal edge") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(3, 2, -1), Vector(0, 0, 1))).has_value());
    }
    SECTION("below the horizontal edge") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(1, -1, -1), Vector(0, 0, 1))).has_value());
    }
    SECTION("left of the vertical edge") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(-1, 1, -1), Vector(0, 0, 1))).has_value());
    }
}

TEST_CASE("a triangle requires a forward hit on its plane") {
    const Triangle triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                            Material(Colour(0, 1, 0)));

    SECTION("behind the ray") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(1, 1, 6), Vector(0, 0, 1))).has_value());
    }
    SECTION("at the ray origin") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(1, 1, 4), Vector(0, 0, 1))).has_value());
    }
    SECTION("parallel to the ray") {
        REQUIRE_FALSE(triangle.hit(Ray(Vector(1, 1, -1), Vector(1, 0, 0))).has_value());
    }
}

TEST_CASE("a ray from the back can hit a triangle edge") {
    const Triangle triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                            Material(Colour(0, 1, 0)));
    const std::optional<Hit> hit = triangle.hit(Ray(Vector(2, 1.5, 6), Vector(0, 0, -1)));

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, Catch::Matchers::WithinAbs(2, tolerance));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
}

TEST_CASE("a triangle with collinear corners has no hit") {
    const Triangle triangle(Vector(0, 0, 4), Vector(1, 1, 4), Vector(2, 2, 4),
                            Material(Colour(0, 1, 0)));

    REQUIRE_FALSE(triangle.hit(Ray(Vector(1, 1, -1), Vector(0, 0, 1))).has_value());
}
