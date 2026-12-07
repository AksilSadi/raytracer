#pragma once

#include "render/camera.h"
#include "scene/scene.h"

#include <filesystem>
#include <iosfwd>

struct SceneSetup {
    Camera camera;
    Scene scene;
    int width;
    int height;
};

SceneSetup loadScene(std::istream& input, const std::filesystem::path& directory = {});
SceneSetup loadScene(const std::filesystem::path& path);
