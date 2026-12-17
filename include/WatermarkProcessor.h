#pragma once

// Студент 2: наложение водяного знака на изображение (24-битное BMP).
// Работает с классом ImageBMP, который написан студентом 1.

#include "ImageBMP.h"

// Куда ставить водяной знак на основном изображении.
enum class WatermarkPosition {
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
    Center
};

// Что делать, если водяной знак больше основного изображения
// (хотя бы по одной из сторон).
enum class OversizePolicy {
    Error,  // вернуть ошибку MarkTooLarge, основное изображение не меняется
    Crop    // наложить только по пересечению областей
};

enum class WatermarkStatus {
    Ok,
    EmptyImage,         // у одного из изображений нулевая ширина/высота
    UnsupportedFormat,  // поддерживается только 24 бита на пиксель
    MarkTooLarge        // водяной знак больше основного (при OversizePolicy::Error)
};

struct WatermarkOptions {
    WatermarkPosition position = WatermarkPosition::BottomRight;
    OversizePolicy oversize = OversizePolicy::Crop;
    // Непрозрачность водяного знака: 0.0 - не виден, 1.0 - полностью заменяет пиксели.
    double opacity = 1.0;
};

class WatermarkProcessor {
public:
    // Накладывает mark на base (base изменяется на месте).
    // Меняются только пиксели в области под водяным знаком.
    // Допустимо передать один и тот же объект и как base, и как mark.
    static WatermarkStatus applyWatermark(ImageBMP& base,
                                          const ImageBMP& mark,
                                          const WatermarkOptions& options = WatermarkOptions());

    // Текст ошибки для вывода пользователю.
    static const char* statusMessage(WatermarkStatus status);
};

// Удобная обёртка в виде обычной функции: applyWatermark(base, mark).
inline WatermarkStatus applyWatermark(ImageBMP& base,
                                      const ImageBMP& mark,
                                      const WatermarkOptions& options = WatermarkOptions()) {
    return WatermarkProcessor::applyWatermark(base, mark, options);
}
