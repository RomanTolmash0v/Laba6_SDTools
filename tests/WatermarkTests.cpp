#include "ImageBMP.h"
#include "WatermarkProcessor.h"

#include <cstdlib>
#include <filesystem>
#include <iostream>

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

bool equal(Pixel a, Pixel b) {
    return a.r == b.r && a.g == b.g && a.b == b.b;
}

int main() {
    // Полупрозрачный красный знак на зелёном фоне.
    ImageBMP base(5, 5, Pixel{0, 255, 0});
    ImageBMP mark(2, 2, Pixel{255, 0, 0});

    check(applyWatermark(base, mark) == WatermarkStatus::Ok,
          "Default watermark");

    for (unsigned y = 0; y < 5; ++y) {
        for (unsigned x = 0; x < 5; ++x) {
            Pixel expected = (x >= 3 && y >= 3)
                ? Pixel{128, 127, 0}
                : Pixel{0, 255, 0};

            check(equal(base.at(x, y), expected),
                  "Position and blend");
        }
    }

    // Белый знак осветляет, чёрный затемняет.
    ImageBMP light(1, 1, Pixel{100, 100, 100});
    ImageBMP dark = light;

    check(applyWatermark(light, ImageBMP(1, 1, Pixel{255, 255, 255}))
          == WatermarkStatus::Ok, "White mark");

    check(applyWatermark(dark, ImageBMP(1, 1, Pixel{0, 0, 0}))
          == WatermarkStatus::Ok, "Black mark");

    check(equal(light.at(0, 0), Pixel{178, 178, 178}), "Lightening");
    check(equal(dark.at(0, 0), Pixel{50, 50, 50}), "Darkening");

    // Наложение изображения на себя.
    ImageBMP self(2, 1, Pixel{10, 20, 30});
    self.at(1, 0) = Pixel{200, 150, 100};

    check(applyWatermark(self, self) == WatermarkStatus::Ok,
          "Self blend");
    check(equal(self.at(0, 0), Pixel{10, 20, 30}), "Self first pixel");
    check(equal(self.at(1, 0), Pixel{200, 150, 100}), "Self second pixel");

    // Слишком большой водяной знак.
    ImageBMP small(1, 1, Pixel{0, 0, 0});
    ImageBMP large(3, 3, Pixel{255, 255, 255});

    WatermarkOptions options;
    options.oversize = OversizePolicy::Error;

    check(applyWatermark(small, large, options)
          == WatermarkStatus::MarkTooLarge, "Oversize error");

    check(equal(small.at(0, 0), Pixel{0, 0, 0}), "No changes on error");

    options.oversize = OversizePolicy::Crop;

    check(applyWatermark(small, large, options)
          == WatermarkStatus::Ok, "Crop");

    check(equal(small.at(0, 0), Pixel{128, 128, 128}), "Cropped pixel");

    // Сохранение и повторная загрузка результата.
    const char* path = "watermark_test_result.bmp";
    base.save(path);

    ImageBMP loaded;
    loaded.load(path);
    std::filesystem::remove(path);

    check(loaded.width() == 5 && loaded.height() == 5,
          "Result dimensions");

    for (unsigned y = 0; y < 5; ++y) {
        for (unsigned x = 0; x < 5; ++x) {
            check(equal(base.at(x, y), loaded.at(x, y)),
                  "Saved pixel");
        }
    }

    std::cout << "All watermark tests passed\n";
    return 0;
}
