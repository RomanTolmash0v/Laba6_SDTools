#include "WatermarkProcessor.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace {

// ---------------------------------------------------------------------------
// Единственное место, которое знает, как устроен ImageBMP студента 1.
// Если у него методы называются иначе - правим только эти функции.
// Ожидается, что getPixel/setPixel используют координаты с началом в левом
// верхнем углу (x вправо, y вниз) и сами учитывают порядок строк bottom-up
// и выравнивание строк до 4 байт.
// ---------------------------------------------------------------------------
struct Rgb {
    std::uint8_t r, g, b;
};

int imageWidth(const ImageBMP& img)  { return img.getWidth(); }
int imageHeight(const ImageBMP& img) { return img.getHeight(); }
int imageBpp(const ImageBMP& img)    { return img.getBitsPerPixel(); }

Rgb readPixel(const ImageBMP& img, int x, int y) {
    Rgb p;
    img.getPixel(x, y, p.r, p.g, p.b);
    return p;
}

void writePixel(ImageBMP& img, int x, int y, const Rgb& p) {
    img.setPixel(x, y, p.r, p.g, p.b);
}

// ---------------------------------------------------------------------------

// Смешивание одного канала: alpha в диапазоне 0..255.
// Целочисленная формула с округлением; при base == mark результат равен base
// при любом alpha, поэтому "самого на себя" ничего не портит.
std::uint8_t blendChannel(std::uint8_t base, std::uint8_t mark, int alpha) {
    int v = (mark * alpha + base * (255 - alpha) + 127) / 255;
    return static_cast<std::uint8_t>(v);
}

// Координаты левого верхнего угла водяного знака в системе основного
// изображения. Могут быть отрицательными, если знак больше основного.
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

}  // namespace

WatermarkStatus WatermarkProcessor::applyWatermark(ImageBMP& base,
                                                   const ImageBMP& mark,
                                                   const WatermarkOptions& options) {
    const int bw = imageWidth(base);
    const int bh = imageHeight(base);
    const int mw = imageWidth(mark);
    const int mh = imageHeight(mark);

    if (bw <= 0 || bh <= 0 || mw <= 0 || mh <= 0) {
        return WatermarkStatus::EmptyImage;
    }
    if (imageBpp(base) != 24 || imageBpp(mark) != 24) {
        return WatermarkStatus::UnsupportedFormat;
    }
    if ((mw > bw || mh > bh) && options.oversize == OversizePolicy::Error) {
        return WatermarkStatus::MarkTooLarge;
    }

    // Копируем пиксели знака заранее: так результат не зависит от того,
    // что base и mark могут быть одним и тем же объектом.
    std::vector<Rgb> markPixels(static_cast<std::size_t>(mw) * mh);
    for (int y = 0; y < mh; ++y) {
        for (int x = 0; x < mw; ++x) {
            markPixels[static_cast<std::size_t>(y) * mw + x] = readPixel(mark, x, y);
        }
    }

    int x0 = 0, y0 = 0;
    computeOrigin(options.position, bw, bh, mw, mh, x0, y0);

    // Прозрачность 0..1 -> 0..255 (значения вне диапазона обрезаются).
    const double opacity = std::min(1.0, std::max(0.0, options.opacity));
    const int alpha = static_cast<int>(std::lround(opacity * 255.0));

    // Пересечение прямоугольника знака с основным изображением,
    // в координатах знака: [xs, xe) x [ys, ye).
    const int xs = std::max(0, -x0);
    const int xe = std::min(mw, bw - x0);
    const int ys = std::max(0, -y0);
    const int ye = std::min(mh, bh - y0);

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
