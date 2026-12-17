#pragma once

/**
 * @file WatermarkProcessor.h
 * @brief Наложение водяного знака на 24-битное BMP-изображение.
 *
 * Модуль работает с классом @c ImageBMP и сам не читает и не пишет файлы:
 * загрузка и сохранение выполняются через @c ImageBMP::load и @c ImageBMP::save.
 */

#include "ImageBMP.h"

/**
 * @brief Положение водяного знака на основном изображении.
 */
enum class WatermarkPosition {
    TopLeft,      ///< Левый верхний угол.
    TopRight,     ///< Правый верхний угол.
    BottomLeft,   ///< Левый нижний угол.
    BottomRight,  ///< Правый нижний угол.
    Center        ///< По центру.
};

/**
 * @brief Поведение, если водяной знак больше основного изображения.
 *
 * Знак считается большим, если он превышает основное изображение
 * хотя бы по одной из сторон.
 */
enum class OversizePolicy {
    Error,  ///< Вернуть @c MarkTooLarge, основное изображение не менять.
    Crop    ///< Наложить только пересечение, остальную часть знака отбросить.
};

/**
 * @brief Результат наложения водяного знака.
 */
enum class WatermarkStatus {
    Ok,                ///< Знак успешно наложен.
    EmptyImage,        ///< У одного из изображений нулевая ширина или высота.
    UnsupportedFormat, ///< Глубина цвета одного из изображений не равна 24 бита.
    MarkTooLarge       ///< Знак больше основного изображения при @c OversizePolicy::Error.
};

/**
 * @brief Настройки наложения водяного знака.
 *
 * По умолчанию знак ставится в правый нижний угол, при слишком большом
 * размере обрезается по пересечению и накладывается полностью непрозрачным.
 */
struct WatermarkOptions {
    /// Положение знака на основном изображении.
    WatermarkPosition position = WatermarkPosition::BottomRight;

    /// Поведение, если знак больше основного изображения.
    OversizePolicy oversize = OversizePolicy::Crop;

    /**
     * @brief Непрозрачность знака.
     *
     * 0.0 - знак не виден, 1.0 - пиксели основного изображения полностью
     * заменяются. Значения вне отрезка [0, 1] обрезаются до его границ.
     */
    double opacity = 1.0;
};

/**
 * @brief Накладывает водяной знак на изображение.
 *
 * Класс не хранит состояния, все методы статические.
 */
class WatermarkProcessor {
public:
    /**
     * @brief Накладывает водяной знак на основное изображение.
     * @param base Основное изображение. Изменяется на месте, меняются
     *             только пиксели в области под знаком.
     * @param mark Водяной знак. Не изменяется.
     * @param options Положение, поведение для большого знака и непрозрачность.
     * @return @c WatermarkStatus::Ok при успехе, иначе код ошибки.
     *
     * Если знак больше основного изображения и выбрана политика
     * @c OversizePolicy::Crop, накладывается только пересечение областей.
     * При ошибке @p base остаётся нетронутым. Объекты @p base и @p mark
     * могут совпадать: наложение изображения на себя его не меняет.
     *
     * @note Ошибки входных данных возвращаются статусом, а не исключением.
     */
    static WatermarkStatus applyWatermark(ImageBMP& base,
                                          const ImageBMP& mark,
                                          const WatermarkOptions& options = WatermarkOptions());

    /**
     * @brief Возвращает текст статуса для вывода пользователю.
     * @param status Код результата наложения.
     * @return Строка на русском языке. Освобождать её не нужно.
     */
    static const char* statusMessage(WatermarkStatus status);
};

/**
 * @brief Обёртка над @c WatermarkProcessor::applyWatermark.
 *
 * Позволяет вызывать наложение обычной функцией: @c applyWatermark(base, mark).
 * Параметры и результат те же, что у метода класса.
 */
inline WatermarkStatus applyWatermark(ImageBMP& base,
                                      const ImageBMP& mark,
                                      const WatermarkOptions& options = WatermarkOptions()) {
    return WatermarkProcessor::applyWatermark(base, mark, options);
}