#pragma once

// Наложение водяного знака (24-битное BMP) на основное изображение.
// Работает с ImageBMP; чтение и запись файлов - через ImageBMP::load/save.

#include "ImageBMP.h"

// Где разместить знак на основном изображении.
enum class WatermarkPosition {
    TopLeft,
    TopRight,
    BottomLeft,
    BottomRight,
    Center
};

// Что делать, если знак больше основного изображения (хотя бы по одной стороне).
enum class OversizePolicy {
    Error,  // вернуть MarkTooLarge, основное изображение не менять
    Crop    // наложить только пересечение, остальное отбросить
};

// Результат наложения.
enum class WatermarkStatus {
    Ok,
    EmptyImage,         // у одного из изображений нулевой размер
    UnsupportedFormat,  // глубина цвета не 24 бита
    MarkTooLarge        // знак больше основного при OversizePolicy::Error
};

// Настройки наложения. Значения по умолчанию: правый нижний угол,
// обрезка по пересечению, полная непрозрачность.
struct WatermarkOptions {
    WatermarkPosition position = WatermarkPosition::BottomRight;
    OversizePolicy oversize = OversizePolicy::Crop;
    // 0.0 - знак не виден, 1.0 - пиксели полностью заменяются.
    // Значения вне [0, 1] обрезаются до границ отрезка.
    double opacity = 1.0;
};

class WatermarkProcessor {
public:
    // Накладывает mark на base (base меняется на месте, меняется только
    // область под знаком). Исключений не бросает: ошибки возвращаются статусом,
    // при ошибке base не изменяется. base и mark могут быть одним объектом.
    static WatermarkStatus applyWatermark(ImageBMP& base,
                                          const ImageBMP& mark,
                                          const WatermarkOptions& options = WatermarkOptions());

    // Текст статуса для вывода пользователю.
    static const char* statusMessage(WatermarkStatus status);
};

// То же, что WatermarkProcessor::applyWatermark, но обычной функцией.
inline WatermarkStatus applyWatermark(ImageBMP& base,
                                      const ImageBMP& mark,
                                      const WatermarkOptions& options = WatermarkOptions()) {
    return WatermarkProcessor::applyWatermark(base, mark, options);
}