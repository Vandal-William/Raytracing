#include <catch2/catch_test_macros.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include "colour/colour.h"
#include "image/image.h"
#include "output/jpeg_saver.h"

TEST_CASE("a JPEG file can be read back with the size and colour it was saved with", "[jpeg]") {
    Image image(2, 2);
    for (int row = 0; row < 2; ++row) {
        for (int column = 0; column < 2; ++column) {
            image.setPixel(column, row, Colour(1, 0, 0));
        }
    }

    JpegSaver saver;
    saver.save(image, "test_jpeg_saver.jpg");

    int width = 0;
    int height = 0;
    int channels = 0;
    unsigned char* bytes = stbi_load("test_jpeg_saver.jpg", &width, &height, &channels, 3);
    REQUIRE(bytes != nullptr);
    REQUIRE(width == 2);
    REQUIRE(height == 2);

    // JPEG is lossy: a flat red image reads back close to (255, 0, 0), not necessarily exact.
    for (int i = 0; i < width * height * 3; i += 3) {
        REQUIRE(bytes[i] > 200);
        REQUIRE(bytes[i + 1] < 55);
        REQUIRE(bytes[i + 2] < 55);
    }

    stbi_image_free(bytes);
}
