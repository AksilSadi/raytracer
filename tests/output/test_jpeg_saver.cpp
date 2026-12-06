#include "output/jpeg_saver.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <cstdio>
#include <memory>
#include <stdexcept>

#define STBI_ONLY_JPEG
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

TEST_CASE("JpegSaver writes a JPEG with the expected dimensions and colours", "[output]") {
    Image image(16, 32);
    for (int row = 0; row < image.height(); ++row) {
        const Colour colour = row < 16 ? Colour(1, 0, 0) : Colour(0, 0, 1);
        for (int column = 0; column < image.width(); ++column) {
            image.setPixel(column, row, colour);
        }
    }

    const char* path = "test_output.jpg";
    const JpegSaver saver;
    saver.save(image, path);

    int width = 0;
    int height = 0;
    int channels = 0;
    const std::unique_ptr<unsigned char, decltype(&stbi_image_free)> pixels(
        stbi_load(path, &width, &height, &channels, STBI_rgb), stbi_image_free);
    std::remove(path);

    REQUIRE(pixels != nullptr);
    REQUIRE(width == 16);
    REQUIRE(height == 32);
    CHECK(channels == 3);

    const unsigned char* top = pixels.get() + (4 * width + 8) * STBI_rgb;
    const unsigned char* bottom = pixels.get() + (27 * width + 8) * STBI_rgb;
    const double jpegTolerance = 8.0;
    using Catch::Matchers::WithinAbs;
    CHECK_THAT(top[0], WithinAbs(255, jpegTolerance));
    CHECK_THAT(top[1], WithinAbs(0, jpegTolerance));
    CHECK_THAT(top[2], WithinAbs(0, jpegTolerance));
    CHECK_THAT(bottom[0], WithinAbs(0, jpegTolerance));
    CHECK_THAT(bottom[1], WithinAbs(0, jpegTolerance));
    CHECK_THAT(bottom[2], WithinAbs(255, jpegTolerance));
}

TEST_CASE("JpegSaver reports a path it cannot open", "[output]") {
    const JpegSaver saver;

    REQUIRE_THROWS_AS(saver.save(Image(1, 1), ""), std::runtime_error);
}
