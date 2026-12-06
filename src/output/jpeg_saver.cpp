#include "output/jpeg_saver.h"

#include "colour/colour.h"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <stdexcept>
#include <vector>

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

static unsigned char toByte(double component) {
    return static_cast<unsigned char>(std::lround(255 * std::clamp(component, 0.0, 1.0)));
}

static void writeBytes(void* context, void* data, int size) {
    auto& output = *static_cast<std::ofstream*>(context);
    output.write(static_cast<const char*>(data), size);
}

void JpegSaver::save(const Image& image, const std::string& path) const {
    const int width = image.width();
    const int height = image.height();
    const int maxDimension = 65535;
    if (width <= 0 || height <= 0 || width > maxDimension || height > maxDimension) {
        throw std::runtime_error("Invalid JPEG image dimensions");
    }

    const int channels = 3;
    std::vector<unsigned char> bytes;
    bytes.reserve(static_cast<std::size_t>(width) * height * channels);
    for (int row = 0; row < height; ++row) {
        for (int column = 0; column < width; ++column) {
            const Colour colour = image.pixel(column, row);
            bytes.push_back(toByte(colour.r()));
            bytes.push_back(toByte(colour.g()));
            bytes.push_back(toByte(colour.b()));
        }
    }

    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Could not open JPEG file: " + path);
    }

    const int quality = 90;
    const int encoded =
        stbi_write_jpg_to_func(writeBytes, &output, width, height, channels, bytes.data(), quality);
    output.close();
    if (encoded == 0 || !output) {
        throw std::runtime_error("Could not write JPEG file: " + path);
    }
}
