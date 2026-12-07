#include "input/obj_loader.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>

TEST_CASE("OBJ vertex indices build two triangles that share an edge") {
    std::istringstream input(
        "v 0 0 4\n"
        "v 0 2 4\n"
        "v 2 2 4\n"
        "v 2 0 4\n"
        "f 1 2 3\n"
        "f 1 3 4\n");
    const Material material(Colour(0, 1, 0), 0.25);
    const TriangleMesh mesh = loadObj(input, material);

    CHECK(mesh.triangleCount() == 2);
    const std::optional<Hit> upper = mesh.hit(Ray(Vector(0.5, 1.5, -1), Vector(0, 0, 2)));
    REQUIRE(upper.has_value());
    REQUIRE_THAT(upper->t, Catch::Matchers::WithinAbs(2.5, tolerance));
    requireVectorsEqual(upper->point, Vector(0.5, 1.5, 4));
    requireVectorsEqual(upper->normal, Vector(0, 0, -1));
    requireColoursEqual(upper->material.colour(), Colour(0, 1, 0));
    CHECK(upper->material.reflectivity() == 0.25);
    REQUIRE(mesh.hit(Ray(Vector(1.5, 0.5, -1), Vector(0, 0, 1))).has_value());
}

TEST_CASE("OBJ uses relative position indices and ignores texture and normal references") {
    const std::string records =
        "# mesh metadata\n"
        "\n"
        "mtllib ignored.mtl\n"
        "o panel\n"
        "  v 0 0 4 1\n"
        "v 0 3 4\n"
        "v 4 0 4\n"
        "vt 0 0\n"
        "vt 0 1\n"
        "vt 1 0\n"
        "vn 0 1 0\n"
        "g front\n"
        "usemtl ignored\n"
        "s off\n";
    std::string face;

    SECTION("texture and normal indices") {
        face = "f -3/1/1 -2/2/1 -1/3/1";
    }
    SECTION("normal indices only") {
        face = "f -3//1 -2//1 -1//1";
    }
    SECTION("texture indices only") {
        face = "f -3/1 -2/2 -1/3";
    }

    std::istringstream input(records + face + " # a triangle\nv 100 100 8\n");
    const TriangleMesh mesh = loadObj(input, Material(Colour(1, 0, 0)));
    const std::optional<Hit> hit = mesh.hit(Ray(Vector(1, 1, -1), Vector(0, 0, 1)));

    CHECK(mesh.triangleCount() == 1);
    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(1, 1, 4));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
}

TEST_CASE("OBJ quadrilateral faces are triangulated and translated") {
    std::istringstream input(
        "v 0 0 4\n"
        "v 0 2 4\n"
        "v 2 2 4\n"
        "v 2 0 4\n"
        "f 1/1/1 2/2/1 3/3/1 4/4/1\n");
    const TriangleMesh mesh = loadObj(input, Material(Colour(1, 0, 0)), Vector(10, 0, 0));
    const std::optional<Hit> hit = mesh.hit(Ray(Vector(10.5, 1.5, -1), Vector(0, 0, 1)));

    CHECK(mesh.triangleCount() == 2);
    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(10.5, 1.5, 4));
}

TEST_CASE("OBJ reports invalid faces with their line number") {
    const std::string vertices = "v 0 0 4\nv 0 2 4\nv 2 2 4\nv 2 0 4\n";
    const Material material(Colour(1, 1, 1));

    SECTION("a face needs at least three vertices") {
        std::istringstream input(vertices + "f 1 2\n");
        REQUIRE_THROWS_WITH(
            loadObj(input, material),
            "OBJ line 5: expected at least three face vertices");
    }
    SECTION("a positive index refers beyond the defined vertices") {
        std::istringstream input(vertices + "f 1 2 5\n");
        REQUIRE_THROWS_WITH(loadObj(input, material), "OBJ line 5: vertex index out of range");
    }
    SECTION("a negative index refers before the first vertex") {
        std::istringstream input(vertices + "f -5 -2 -1\n");
        REQUIRE_THROWS_WITH(loadObj(input, material), "OBJ line 5: vertex index out of range");
    }
    SECTION("zero is not an OBJ vertex index") {
        std::istringstream input(vertices + "f 0 2 3\n");
        REQUIRE_THROWS_WITH(loadObj(input, material), "OBJ line 5: invalid vertex index");
    }
    SECTION("an index must be a whole integer token") {
        std::istringstream input(vertices + "f 1x 2 3\n");
        REQUIRE_THROWS_WITH(loadObj(input, material), "OBJ line 5: invalid vertex index");
    }
}

TEST_CASE("OBJ rejects an incomplete vertex") {
    std::istringstream input("v 1 2\n");

    REQUIRE_THROWS_WITH(loadObj(input, Material(Colour(1, 1, 1))),
                        "OBJ line 1: expected three finite vertex coordinates");
}

TEST_CASE("OBJ rejects a file with no triangular faces") {
    std::istringstream input("v 1 2 3\n");

    REQUIRE_THROWS_WITH(loadObj(input, Material(Colour(1, 1, 1))),
                        "OBJ contains no triangular faces");
}

TEST_CASE("OBJ reports a file it cannot open") {
    REQUIRE_THROWS_AS(loadObj("missing_obj_loader_fixture/mesh.obj", Material(Colour(1, 1, 1))),
                      std::runtime_error);
}
