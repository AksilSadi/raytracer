#include "input/scene_loader.h"
#include "output/jpeg_saver.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <string>

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << "Usage: raytracer [scene.json]\n";
        return 1;
    }

    const std::filesystem::path scenePath = argc == 2 ? argv[1] : "examples/scene.json";
    try {
        const SceneSetup setup = loadScene(scenePath);
        const Image image = setup.camera.render(setup.scene, setup.width, setup.height);
        const std::string path = "image.jpg";
        JpegSaver saver;
        saver.save(image, path);
        std::cout << path << '\n';
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    return 0;
}
