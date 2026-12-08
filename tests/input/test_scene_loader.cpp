#include "input/scene_loader.h"
#include "test_helpers.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>

static std::string sceneJson(const std::string& shapes, const std::string& extraFields = "") {
    return R"({
        "camera": {"eye": [1, 2, -1], "screenCentre": [4, 6, 0], "screenWidth": 5},
        "image": {"width": 5, "height": 3},
        "toLight": [0, 3, -4],
        "shapes": )" + shapes + extraFields + "}";
}

TEST_CASE("a scene file supplies the camera, image size, sun and sky") {
    std::istringstream input(sceneJson("[]", R"(, "background": [0.25, 0.5, 0.75])"));
    const SceneSetup setup = loadScene(input);

    REQUIRE(setup.width == 5);
    REQUIRE(setup.height == 3);
    requireVectorsEqual(setup.scene.toLight(), Vector(0, 0.6, -0.8));
    requireColoursEqual(setup.scene.backgroundColour(), Colour(0.25, 0.5, 0.75));
    const Ray ray = setup.camera.rayThroughPixel(4, 0, setup.width, setup.height);
    requireVectorsEqual(ray.origin(), Vector(1, 2, -1));
    requireVectorsEqual(ray.direction(), Vector(5, 5, 1));
}

TEST_CASE("a client scene file supplies object vectors and rendering settings") {
    std::istringstream input(R"({
        "image": {"width": 1920, "height": 1080},
        "camera": {
            "eye": {"x": 0, "y": 0, "z": -1},
            "screenCentre": {"x": 0, "y": 0, "z": 0},
            "screenWidth": 1
        },
        "reflections": 4,
        "ambient": 0.1,
        "background": {"r": 0.45, "g": 0.62, "b": 0.85},
        "sun": {"direction": {"x": 1, "y": -1.5, "z": 0.8}},
        "objects": [{
            "type": "sphere",
            "name": "mirror",
            "position": {"x": -2.7, "y": 0, "z": 8},
            "radius": 1,
            "material": {
                "colour": {"r": 0.1, "g": 0.4, "b": 0.45},
                "reflectivity": 0.6
            }
        }]
    })");
    const SceneSetup setup = loadScene(input);
    const std::optional<Hit> hit = setup.scene.nearestHit(
        Ray(Vector(-2.7, 0, -1), Vector(0, 0, 1)));

    CHECK(setup.width == 1920);
    CHECK(setup.height == 1080);
    CHECK(setup.scene.reflections() == 4);
    CHECK(setup.scene.ambient() == 0.1);
    requireColoursEqual(setup.scene.backgroundColour(), Colour(0.45, 0.62, 0.85));
    requireVectorsEqual(setup.scene.toLight(), Vector(-1, 1.5, -0.8).normalised());
    REQUIRE(hit.has_value());
    requireVectorsEqual(hit->point, Vector(-2.7, 0, 7));
    requireColoursEqual(hit->material.colour(), Colour(0.1, 0.4, 0.45));
    CHECK(hit->material.reflectivity() == 0.6);
}

TEST_CASE("the official Set 1 scene and models load") {
    const SceneSetup setup = loadScene(
        std::filesystem::path(RAYTRACER_SOURCE_DIR) / "examples/set-1/set.json");
    const std::optional<Hit> cubeHit = setup.scene.nearestHit(
        Ray(Vector(2.7, 0, -1), Vector(0, 0, 1)));
    const std::optional<Hit> mirrorHit = setup.scene.nearestHit(
        Ray(Vector(-2.7, 0, -1), Vector(0, 0, 1)));

    CHECK(setup.width == 1920);
    CHECK(setup.height == 1080);
    CHECK(setup.scene.reflections() == 4);
    CHECK(setup.scene.ambient() == 0.1);
    REQUIRE(cubeHit.has_value());
    requireVectorsEqual(cubeHit->point, Vector(2.7, 0, 7));
    REQUIRE(mirrorHit.has_value());
    requireColoursEqual(mirrorHit->material.colour(), Colour(0.1, 0.35, 0.5));
    CHECK(mirrorHit->material.reflectivity() == 0.6);
}

TEST_CASE("a scene file builds primitives with their materials") {
    std::string shape;
    double reflectivity = 0.0;
    SECTION("sphere") {
        shape = R"({
            "type": "sphere", "centre": [1, 1, 6], "radius": 2,
            "material": {"colour": [0.25, 0.5, 0.75], "reflectivity": 0.25}
        })";
        reflectivity = 0.25;
    }
    SECTION("plane") {
        shape = R"({
            "type": "plane", "point": [0, 0, 4], "normal": [0, 0, -2],
            "material": {"colour": [0.25, 0.5, 0.75]}
        })";
    }
    SECTION("triangle") {
        shape = R"({
            "type": "triangle", "vertices": [[0, 0, 4], [0, 3, 4], [4, 0, 4]],
            "material": {"colour": [0.25, 0.5, 0.75]}
        })";
    }

    std::istringstream input(sceneJson("[" + shape + "]"));
    const SceneSetup setup = loadScene(input);
    requireColoursEqual(setup.scene.backgroundColour(), Colour(0, 0, 0));
    const Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));
    const std::optional<Hit> hit = setup.scene.nearestHit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, Catch::Matchers::WithinAbs(5, tolerance));
    requireVectorsEqual(hit->point, Vector(1, 1, 4));
    requireVectorsEqual(hit->normal, Vector(0, 0, -1));
    requireColoursEqual(hit->material.colour(), Colour(0.25, 0.5, 0.75));
    CHECK(hit->material.reflectivity() == reflectivity);
}

class SceneTestDirectory {
public:
    SceneTestDirectory()
        : path(std::filesystem::temp_directory_path() /
               ("raytracer-test-scene-" + std::to_string(
                   std::chrono::steady_clock::now().time_since_epoch().count()))) {
        if (!std::filesystem::create_directory(path)) {
            throw std::runtime_error("Could not create a temporary scene test directory");
        }
    }

    ~SceneTestDirectory() {
        std::error_code error;
        std::filesystem::remove(path / "panel.obj", error);
        std::filesystem::remove(path / "test.json", error);
        std::filesystem::remove(path, error);
    }

    const std::filesystem::path path;
};

TEST_CASE("an OBJ path is resolved from the directory of the scene file") {
    const SceneTestDirectory fixture;
    std::ofstream(fixture.path / "panel.obj") << "v 0 0 4\nv 0 3 4\nv 4 0 4\nf 1 2 3\n";
    std::ofstream(fixture.path / "test.json") << sceneJson(R"([{
        "type": "mesh", "path": "panel.obj", "material": {"colour": [0, 1, 0]}
    }])");
    const SceneSetup setup = loadScene(fixture.path / "test.json");
    const Ray ray(Vector(1, 1, -1), Vector(0, 0, 1));
    const std::optional<Hit> hit = setup.scene.nearestHit(ray);

    REQUIRE(hit.has_value());
    REQUIRE_THAT(hit->t, Catch::Matchers::WithinAbs(5, tolerance));
    requireColoursEqual(hit->material.colour(), Colour(0, 1, 0));
}

TEST_CASE("scene files report malformed JSON and missing files") {
    using Catch::Matchers::ContainsSubstring;

    SECTION("malformed JSON") {
        std::istringstream input("{ invalid");
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("Invalid scene JSON"));
    }
    SECTION("missing file") {
        REQUIRE_THROWS_WITH(loadScene("missing_scene_fixture/test.json"),
                            ContainsSubstring("Could not open scene file"));
    }
}

TEST_CASE("scene files reject invalid render settings") {
    using Catch::Matchers::ContainsSubstring;

    SECTION("a fractional image width") {
        std::istringstream input(R"({
            "camera": {"eye": [0, 0, -1], "screenCentre": [0, 0, 0], "screenWidth": 2},
            "image": {"width": 5.5, "height": 3}, "toLight": [0, 0, -1], "shapes": []
        })");
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("image.width"));
    }
    SECTION("image dimensions that overflow the pixel count") {
        std::istringstream input(R"({
            "camera": {"eye": [0, 0, -1], "screenCentre": [0, 0, 0], "screenWidth": 2},
            "image": {"width": 65535, "height": 65535}, "toLight": [0, 0, -1], "shapes": []
        })");
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("pixel count"));
    }
    SECTION("a zero sun direction") {
        std::istringstream input(R"({
            "camera": {"eye": [0, 0, -1], "screenCentre": [0, 0, 0], "screenWidth": 2},
            "image": {"width": 5, "height": 3}, "toLight": [0, 0, 0], "shapes": []
        })");
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("toLight must be nonzero"));
    }
    SECTION("an unsupported shape") {
        std::istringstream input(sceneJson(R"([{
            "type": "box", "material": {"colour": [1, 1, 1]}
        }])"));
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("Unknown shape type 'box'"));
    }
    SECTION("an invalid sphere radius") {
        std::istringstream input(sceneJson(R"([{
            "type": "sphere", "centre": [0, 0, 4], "radius": 0,
            "material": {"colour": [1, 1, 1]}
        }])"));
        REQUIRE_THROWS_WITH(loadScene(input), ContainsSubstring("sphere.radius"));
    }
}
