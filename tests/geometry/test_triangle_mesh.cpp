#include "geometry/triangle_mesh.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <optional>
#include <vector>

TEST_CASE("a triangle mesh returns its nearest triangle as one Shape") {
    const TriangleMesh mesh({
        Triangle(Vector(0, 0, 8), Vector(0, 3, 8), Vector(4, 0, 8),
                 Material(Colour(1, 0, 0))),
        Triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                 Material(Colour(0, 1, 0))),
    });
    const Shape& shape = mesh;
    const Ray ray(Vector(1, 1, -1), Vector(0, 0, 2));
    const std::optional<Hit> hit = shape.hit(ray);

    CHECK(mesh.triangleCount() == 2);
    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, Catch::Matchers::WithinAbs(2.5, tolerance));
    requireVectorsEqual(hit->point, Vector(1, 1, 4));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("a triangle mesh can be empty or missed by a ray") {
    const Ray ray(Vector(5, 5, -1), Vector(0, 0, 1));

    SECTION("empty mesh") {
        const TriangleMesh mesh(std::vector<Triangle>{});
        CHECK(mesh.triangleCount() == 0);
        REQUIRE_FALSE(mesh.hit(ray).has_value());
    }
    SECTION("ray outside the mesh") {
        const TriangleMesh mesh({
            Triangle(Vector(0, 0, 4), Vector(0, 3, 4), Vector(4, 0, 4),
                     Material(Colour(0, 1, 0))),
        });
        REQUIRE_FALSE(mesh.hit(ray).has_value());
    }
}
