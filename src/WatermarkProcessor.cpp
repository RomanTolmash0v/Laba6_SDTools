#include "WatermarkProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

/// Пиксель внутри модуля.
struct Rgb {
    std::uint8_t r, g, b;
};

/*
 * Доступ к ImageBMP собран в пяти функциях ниже (imageWidth, imageHeight,
 * imageBpp, readPixel, writePixel): при смене интерфейса ImageBMP править
 * нужно только их. Координаты считаются от левого верхнего угла
 * (x вправо, y вниз).
 */

/// Ширина изображения в пикселях.
int imageWidth(const ImageBMP& img)  { return static_cast<int>(img.width()); }

/// Высота изображения в пикселях.
int imageHeight(const ImageBMP& img) { return static_cast<int>(img.height()); }

/// Глубина цвета изображения в битах на пиксель.
int imageBpp(const ImageBMP& img)    { return static_cast<int>(img.bit_depth()); }

/**
 * @brief Читает пиксель изображения.
 * @param img Изображение.
 * @param x Столбец.
 * @param y Строка.
 * @return Значение пикселя.
 */
Rgb readPixel(const ImageBMP& img, int x, int y) {
    const Pixel& p = img.at(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
    return Rgb{p.r, p.g, p.b};
}

/**
 * @brief Записывает пиксель в изображение.
 * @param img Изображение.
 * @param x Столбец.
 * @param y Строка.
 * @param c Новое значение пикселя.
 */
void writePixel(ImageBMP& img, int x, int y, const Rgb& c) {
    Pixel& p = img.at(static_cast<std::uint32_t>(x), static_cast<std::uint32_t>(y));
    p.r = c.r;
    p.g = c.g;
    p.b = c.b;
}

/**
 * @brief Смешивает один цветовой канал основного изображения и знака.
 * @param base Значение канала основного изображения.
 * @param mark Значение канала знака.
 * @param alpha Вес знака от 0 до 255 (255 - берётся только знак).
 * @return Результат смешивания.
 *
 * Расчёт целочисленный, с округлением до ближайшего. При @p base == @p mark
 * результат равен @p base при любом @p alpha.
 */
std::uint8_t blendChannel(std::uint8_t base, std::uint8_t mark, int alpha) {
    int v = (mark * alpha + base * (255 - alpha) + 127) / 255;
    return static_cast<std::uint8_t>(v);
}

/**
 * @brief Вычисляет положение левого верхнего угла знака на основном изображении.
 * @param pos Выбранное положение.
 * @param bw Ширина основного изображения.
 * @param bh Высота основного изображения.
 * @param mw Ширина знака.
 * @param mh Высота знака.
 * @param[out] x0 Столбец левого верхнего угла знака.
 * @param[out] y0 Строка левого верхнего угла знака.
 *
 * Если знак больше основного изображения, @p x0 или @p y0 отрицательны.
 * При нечётной разности размеров в центре лишний пиксель остаётся
 * справа и снизу.
 */
void computeOrigin(WatermarkPosition pos, int bw, int bh, int mw, int mh,
                   int& x0, int& y0) {
    switch (pos) {
        case WatermarkPosition::TopLeft:
            x0 = 0;       y0 = 0;       break;
        case WatermarkPosition::TopRight:
            x0 = bw - mw; y0 = 0;       break;
        case WatermarkPosition::BottomLeft:
            x0 = 0;       y0 = bh - mh; break;
        case WatermarkPosition::BottomRight:
            x0 = bw - mw; y0 = bh - mh; break;
        case WatermarkPosition::Center:
            x0 = (bw - mw) / 2; y0 = (bh - mh) / 2; break;
    }
}

}

WatermarkStatus WatermarkProcessor::applyWatermark(ImageBMP& base,
                                                   const ImageBMP& mark,
                                                   const WatermarkOptions& options) {
    const int bw = imageWidth(base);
    const int bh = imageHeight(base);
    const int mw = imageWidth(mark);
    const int mh = imageHeight(mark);

    // Проверки входных данных.
    if (bw <= 0 || bh <= 0 || mw <= 0 || mh <= 0) {
        return WatermarkStatus::EmptyImage;
    }
    if (imageBpp(base) != 24 || imageBpp(mark) != 24) {
        return WatermarkStatus::UnsupportedFormat;
    }
    if ((mw > bw || mh > bh) && options.oversize == OversizePolicy::Error) {
        return WatermarkStatus::MarkTooLarge;
    }

    // Копия пикселей знака: результат не зависит от того,
    // что base и mark могут быть одним объектом.
    std::vector<Rgb> markPixels(static_cast<std::size_t>(mw) * mh);
    for (int y = 0; y < mh; ++y) {
        for (int x = 0; x < mw; ++x) {
            markPixels[static_cast<std::size_t>(y) * mw + x] = readPixel(mark, x, y);
        }
    }

    // Положение знака на основном изображении.
    int x0 = 0, y0 = 0;
    computeOrigin(options.position, bw, bh, mw, mh, x0, y0);

    // Непрозрачность 0..1 переводим в alpha 0..255.
    const double opacity = std::min(1.0, std::max(0.0, options.opacity));
    const int alpha = static_cast<int>(std::lround(opacity * 255.0));

    // Пересечение знака с основным изображением в координатах знака:
    // столбцы [xs, xe), строки [ys, ye). Если знак меньше основного - весь знак.
    const int xs = std::max(0, -x0);
    const int xe = std::min(mw, bw - x0);
    const int ys = std::max(0, -y0);
    const int ye = std::min(mh, bh - y0);

    // Смешиваем каждый канал пикселя знака и основного изображения.
    for (int my = ys; my < ye; ++my) {
        for (int mx = xs; mx < xe; ++mx) {
            const int bx = x0 + mx;
            const int by = y0 + my;
            const Rgb m = markPixels[static_cast<std::size_t>(my) * mw + mx];
            const Rgb b = readPixel(base, bx, by);
            const Rgb out = {
                blendChannel(b.r, m.r, alpha),
                blendChannel(b.g, m.g, alpha),
                blendChannel(b.b, m.b, alpha)
            };
            writePixel(base, bx, by, out);
        }
    }
    return WatermarkStatus::Ok;
}

const char* WatermarkProcessor::statusMessage(WatermarkStatus status) {
    switch (status) {
        case WatermarkStatus::Ok:
            return "Водяной знак успешно наложен";
        case WatermarkStatus::EmptyImage:
            return "Одно из изображений пустое";
        case WatermarkStatus::UnsupportedFormat:
            return "Поддерживаются только 24-битные изображения";
        case WatermarkStatus::MarkTooLarge:
            return "Водяной знак больше основного изображения";
    }
    return "Неизвестная ошибка";
}