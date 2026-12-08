#include "input/scene_loader.h"
#include "network/controller.h"
#include "network/worker.h"
#include "output/jpeg_saver.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

static std::uint16_t portFromArgument(const char* argument) {
    const std::string text(argument);
    std::size_t parsedLength = 0;
    const unsigned long value = std::stoul(text, &parsedLength);
    if (parsedLength != text.size() || value == 0 ||
        value > std::numeric_limits<std::uint16_t>::max()) {
        throw std::invalid_argument("Port must be an integer between 1 and 65535");
    }
    return static_cast<std::uint16_t>(value);
}

static int usage() {
    std::cerr << "Usage:\n"
              << "  raytracer [scene.json]\n"
              << "  raytracer controller PORT\n"
              << "  raytracer worker HOST PORT GROUP LOGIN\n";
    return 1;
}

int main(int argc, char* argv[]) {
    try {
        if (argc >= 2 && std::string(argv[1]) == "controller") {
            if (argc != 3) {
                return usage();
            }
            network::runController(portFromArgument(argv[2]));
        }
        if (argc >= 2 && std::string(argv[1]) == "worker") {
            if (argc != 6) {
                return usage();
            }
            network::runWorker(argv[2], portFromArgument(argv[3]), argv[4], argv[5]);
        }
        if (argc > 2) {
            return usage();
        }

        const std::filesystem::path scenePath = argc == 2 ? argv[1] : "examples/scene.json";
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
