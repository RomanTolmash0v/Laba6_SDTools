#include "ImageBMP.h"
#include "WatermarkProcessor.h"

#include <exception>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0]
                  << " <original.bmp> <watermark.bmp> <result.bmp>\n";
        return 1;
    }

    const char* stage = "Loading original image";

    try {
        ImageBMP base;
        ImageBMP mark;

        std::cout << stage << ": " << argv[1] << '\n';
        base.load(argv[1]);

        stage = "Loading watermark";
        std::cout << stage << ": " << argv[2] << '\n';
        mark.load(argv[2]);

        stage = "Applying watermark";
        std::cout << stage << '\n';

        const WatermarkStatus status = applyWatermark(base, mark);

        if (status != WatermarkStatus::Ok) {
            std::cerr << "Error: "
                      << WatermarkProcessor::statusMessage(status) << '\n';
            return 1;
        }

        stage = "Saving result";
        base.save(argv[3]);

        std::cout << "Result saved: " << argv[3] << '\n';
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "Error (" << stage << "): "
                  << e.what() << '\n';
        return 1;
    }
}
