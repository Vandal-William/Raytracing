#include <exception>
#include <iostream>
#include <string>

#include "image/image.h"
#include "io/scene_loader.h"
#include "output/jpeg_saver.h"

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "usage: " << argv[0] << " <scene.json> [image.jpg]\n";
        return 1;
    }

    std::string scenePath = argv[1];
    std::string imagePath = argc > 2 ? argv[2] : "image.jpg";

    try {
        LoadedScene loaded = loadScene(scenePath);
        Image image = loaded.camera.render(loaded.scene, loaded.imageWidth, loaded.imageHeight);

        JpegSaver saver;
        saver.save(image, imagePath);
        std::cout << imagePath << "\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << "\n";
        return 1;
    }
}
