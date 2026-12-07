#include "material/material.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <stdexcept>

TEST_CASE("a material has no reflection by default") {
    const Material material(Colour(1, 0.5, 0));

    CHECK(material.reflectivity() == 0.0);
}

TEST_CASE("a material stores its reflectivity") {
    const Material material(Colour(1, 0.5, 0), 0.25);

    CHECK(material.reflectivity() == 0.25);
}

TEST_CASE("material reflectivity must be between zero and one") {
    REQUIRE_THROWS_AS(Material(Colour(1, 1, 1), -0.25), std::invalid_argument);
    REQUIRE_THROWS_AS(Material(Colour(1, 1, 1), 1.25), std::invalid_argument);
}

TEST_CASE("a material facing the light returns its whole colour") {
    const Material material(Colour(1, 0.5, 0));

    requireColoursEqual(material.colour(), Colour(1, 0.5, 0));
    requireColoursEqual(
        material.shade(Vector(0, 0, -1), Vector(0, 0, -1)),
        Colour(1, 0.5, 0)
    );
}

TEST_CASE("a material facing the light at an angle returns a shaded colour") {
    const Material material(Colour(1, 0.5, 0));

    requireColoursEqual(
        material.shade(Vector(0, 0, -1), Vector(0.6, 0, -0.8)),
        Colour(0.8, 0.4, 0)
    );
}

TEST_CASE("a material perpendicular to the light returns black") {
    const Material material(Colour(1, 0.5, 0));

    requireColoursEqual(
        material.shade(Vector(0, 0, -1), Vector(1, 0, 0)),
        Colour(0, 0, 0)
    );
}

TEST_CASE("a material facing away from the light returns black") {
    const Material material(Colour(1, 0.5, 0));

    requireColoursEqual(
        material.shade(Vector(0, 0, -1), Vector(0, 0, 1)),
        Colour(0, 0, 0)
    );
}
