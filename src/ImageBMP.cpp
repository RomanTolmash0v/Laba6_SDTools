// src/ImageBMP.cpp
#include "ImageBMP.h"

#include <algorithm>
#include <cstddef>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

constexpr std::uint16_t BMP_SIGNATURE = 0x4D42;
constexpr std::uint32_t BI_RGB = 0;
constexpr std::uint16_t BITS_PER_PIXEL = 24;

constexpr std::uint32_t FILE_HEADER_SIZE = 14;
constexpr std::uint32_t INFO_HEADER_SIZE = 40;
constexpr std::uint32_t PIXEL_DATA_OFFSET = 54;

// Заголовки BMP имеют фиксированный размер.
// pack(1) отключает выравнивание полей структуры.
#pragma pack(push, 1)

struct BitmapFileHeader {
    std::uint16_t bfType;
    std::uint32_t bfSize;
    std::uint16_t bfReserved1;
    std::uint16_t bfReserved2;
    std::uint32_t bfOffBits;
};

struct BitmapInfoHeader {
    std::uint32_t biSize;
    std::int32_t biWidth;
    std::int32_t biHeight;
    std::uint16_t biPlanes;
    std::uint16_t biBitCount;
    std::uint32_t biCompression;
    std::uint32_t biSizeImage;
    std::int32_t biXPelsPerMeter;
    std::int32_t biYPelsPerMeter;
    std::uint32_t biClrUsed;
    std::uint32_t biClrImportant;
};

#pragma pack(pop)

static_assert(sizeof(BitmapFileHeader) == 14);
static_assert(sizeof(BitmapInfoHeader) == 40);


// Проверка полного чтения заданного количества байтов.
void read_exact(std::ifstream& input,
                char* buffer,
                std::streamsize size,
                const std::string& what) {

    input.read(buffer, size);

    if (input.gcount() != size) {
        throw std::runtime_error(
            "Unexpected end of file while reading " + what
        );
    }
}


// Вычисление размера строки с учётом padding.
// Строка BMP должна занимать количество байтов,
// кратное четырём.
std::uint64_t calculate_row_stride(std::uint32_t width) {
    std::uint64_t raw_size =
        static_cast<std::uint64_t>(width) * 3;

    return (raw_size + 3) & ~std::uint64_t{3};
}


// Проверка размеров изображения и переполнения.
std::size_t checked_pixel_count(
    std::uint32_t width,
    std::uint32_t height
) {
    if (width == 0 || height == 0) {
        throw std::invalid_argument(
            "Image dimensions must be positive"
        );
    }

    if (width > static_cast<std::uint32_t>(
            std::numeric_limits<std::int32_t>::max()) ||
        height > static_cast<std::uint32_t>(
            std::numeric_limits<std::int32_t>::max())) {
        throw std::invalid_argument(
            "Image dimensions are too large"
        );
    }

    std::uint64_t count =
        static_cast<std::uint64_t>(width) * height;

    if (count > std::vector<Pixel>().max_size()) {
        throw std::length_error("Image is too large");
    }

    return static_cast<std::size_t>(count);
}

} // namespace


// Создание изображения заданного размера.
ImageBMP::ImageBMP(
    std::uint32_t width,
    std::uint32_t height,
    Pixel fill
)
    : width_(width),
      height_(height),
      pixels_(checked_pixel_count(width, height), fill) {
}


// Загрузка изображения из BMP.
void ImageBMP::load(const std::string& filename) {

    std::ifstream input(filename, std::ios::binary);

    if (!input.is_open()) {
        throw std::runtime_error(
            "Cannot open input file: " + filename
        );
    }

    BitmapFileHeader file_header{};
    BitmapInfoHeader info_header{};

    // Читаем заголовки непосредственно из файла.
    read_exact(
        input,
        reinterpret_cast<char*>(&file_header),
        sizeof(file_header),
        "BMP file header"
    );

    read_exact(
        input,
        reinterpret_cast<char*>(&info_header),
        sizeof(info_header),
        "BMP info header"
    );

    // Проверяем сигнатуру BMP.
    if (file_header.bfType != BMP_SIGNATURE) {
        throw std::runtime_error("File is not BMP");
    }

    if (info_header.biSize < INFO_HEADER_SIZE) {
        throw std::runtime_error("Unsupported BMP header");
    }

    if (info_header.biWidth <= 0 ||
        info_header.biHeight == 0 ||
        info_header.biHeight == std::numeric_limits<std::int32_t>::min()) {
        throw std::runtime_error("Invalid BMP dimensions");
    }

    if (info_header.biPlanes != 1) {
        throw std::runtime_error("Invalid BMP planes count");
    }

    // Поддерживаем только несжатые 24-битные BMP.
    if (info_header.biBitCount != BITS_PER_PIXEL ||
        info_header.biCompression != BI_RGB) {
        throw std::runtime_error(
            "Only uncompressed 24-bit BMP is supported"
        );
    }

    const std::uint32_t new_width =
        static_cast<std::uint32_t>(info_header.biWidth);

    // Отрицательная высота означает порядок строк top-down.
    const bool top_down = info_header.biHeight < 0;

    const std::uint32_t new_height =
        static_cast<std::uint32_t>(
            top_down
                ? -static_cast<std::int64_t>(info_header.biHeight)
                : info_header.biHeight
        );

    const std::size_t pixel_count =
        checked_pixel_count(new_width, new_height);

    const std::uint64_t row_stride =
        calculate_row_stride(new_width);

    const std::uint64_t image_size =
        row_stride * new_height;

    const std::uint64_t required_file_size =
        static_cast<std::uint64_t>(file_header.bfOffBits)
        + image_size;

    // Проверяем положение начала массива пикселей.
    // Оно может отличаться от 54, если заголовок расширенный.
    const std::uint64_t minimum_pixel_offset =
        FILE_HEADER_SIZE + info_header.biSize;

    if (file_header.bfOffBits < minimum_pixel_offset) {
        throw std::runtime_error("Invalid pixel data offset");
    }

    if (file_header.bfSize != 0 &&
        file_header.bfSize < required_file_size) {
        throw std::runtime_error("Invalid BMP file size");
    }

    if (row_stride > std::numeric_limits<std::size_t>::max() ||
        row_stride > static_cast<std::uint64_t>(
            std::numeric_limits<std::streamsize>::max()) ||
        static_cast<std::uint64_t>(file_header.bfOffBits) >
        static_cast<std::uint64_t>(
            std::numeric_limits<std::streamoff>::max())) {
        throw std::runtime_error("BMP image is too large");
    }

    // Дополнительно проверяем фактическую длину файла.
    input.seekg(0, std::ios::end);

    const std::streamoff actual_file_size = input.tellg();

    if (actual_file_size < 0 ||
        required_file_size >
        static_cast<std::uint64_t>(actual_file_size)) {
        throw std::runtime_error("BMP file is truncated");
    }

    // Переходим к массиву пикселей.
    input.seekg(file_header.bfOffBits, std::ios::beg);

    if (!input) {
        throw std::runtime_error("Cannot seek to pixel data");
    }

    std::vector<Pixel> new_pixels(pixel_count);

    // Буфер для одной строки вместе с padding.
    std::vector<std::uint8_t> row(
        static_cast<std::size_t>(row_stride)
    );

    for (std::uint32_t file_y = 0;
         file_y < new_height;
         ++file_y) {

        // Читаем целую строку, включая padding.
        read_exact(
            input,
            reinterpret_cast<char*>(row.data()),
            static_cast<std::streamsize>(row.size()),
            "BMP pixel row"
        );

        // Преобразуем координату строки.
        // В памяти всегда используем порядок top-down.
        const std::uint32_t image_y =
            top_down ? file_y : (new_height - 1 - file_y);

        for (std::uint32_t x = 0; x < new_width; ++x) {

            const std::size_t offset =
                static_cast<std::size_t>(x) * 3;

            // BMP хранит каналы в порядке BGR.
            // Преобразуем их в RGB.
            new_pixels[
                static_cast<std::size_t>(image_y) * new_width + x
            ] = Pixel{
                row[offset + 2],
                row[offset + 1],
                row[offset]
            };
        }
    }

    // Обновляем объект только после успешного чтения файла.
    width_ = new_width;
    height_ = new_height;
    bit_depth_ = BITS_PER_PIXEL;
    pixels_ = std::move(new_pixels);
}


// Сохранение изображения в BMP.
void ImageBMP::save(const std::string& filename) const {

    if (pixels_.empty() || width_ == 0 || height_ == 0) {
        throw std::runtime_error("Cannot save empty image");
    }

    const std::uint64_t row_stride =
        calculate_row_stride(width_);

    const std::uint64_t image_size =
        row_stride * height_;

    const std::uint64_t file_size =
        PIXEL_DATA_OFFSET + image_size;

    if (image_size > std::numeric_limits<std::uint32_t>::max() ||
        file_size > std::numeric_limits<std::uint32_t>::max() ||
        row_stride > std::numeric_limits<std::size_t>::max() ||
        row_stride > static_cast<std::uint64_t>(
            std::numeric_limits<std::streamsize>::max())) {
        throw std::runtime_error("Image is too large to save");
    }

    BitmapFileHeader file_header{};

    file_header.bfType = BMP_SIGNATURE;
    file_header.bfSize =
        static_cast<std::uint32_t>(file_size);
    file_header.bfOffBits = PIXEL_DATA_OFFSET;

    BitmapInfoHeader info_header{};

    info_header.biSize = INFO_HEADER_SIZE;
    info_header.biWidth = static_cast<std::int32_t>(width_);
    info_header.biHeight = static_cast<std::int32_t>(height_);
    info_header.biPlanes = 1;
    info_header.biBitCount = BITS_PER_PIXEL;
    info_header.biCompression = BI_RGB;
    info_header.biSizeImage =
        static_cast<std::uint32_t>(image_size);

    std::ofstream output(
        filename,
        std::ios::binary | std::ios::trunc
    );

    if (!output.is_open()) {
        throw std::runtime_error(
            "Cannot open output file: " + filename
        );
    }

    // Записываем заголовки.
    output.write(
        reinterpret_cast<const char*>(&file_header),
        sizeof(file_header)
    );

    output.write(
        reinterpret_cast<const char*>(&info_header),
        sizeof(info_header)
    );

    if (!output) {
        throw std::runtime_error("Failed to write BMP headers");
    }

    std::vector<std::uint8_t> row(
        static_cast<std::size_t>(row_stride), 0
    );

    const std::size_t raw_row_size =
        static_cast<std::size_t>(width_) * 3;

    for (std::uint32_t file_y = 0;
         file_y < height_;
         ++file_y) {

        // При положительной высоте BMP записывает строки снизу вверх.
        const std::uint32_t image_y =
            height_ - 1 - file_y;

        for (std::uint32_t x = 0; x < width_; ++x) {

            const Pixel& pixel =
                pixels_[static_cast<std::size_t>(image_y) * width_ + x];

            const std::size_t offset =
                static_cast<std::size_t>(x) * 3;

            // Преобразуем RGB обратно в BGR.
            row[offset]     = pixel.b;
            row[offset + 1] = pixel.g;
            row[offset + 2] = pixel.r;
        }

        // Заполняем padding нулями.
        std::fill(
            row.begin() + static_cast<std::ptrdiff_t>(raw_row_size),
            row.end(),
            0
        );

        output.write(
            reinterpret_cast<const char*>(row.data()),
            static_cast<std::streamsize>(row.size())
        );

        if (!output) {
            throw std::runtime_error("Failed to write BMP pixel data");
        }
    }

    output.flush();

    if (!output) {
        throw std::runtime_error("Failed to finish writing BMP");
    }
}


// Доступ к пикселю по координатам.
Pixel& ImageBMP::at(std::uint32_t x, std::uint32_t y) {

    if (x >= width_ || y >= height_) {
        throw std::out_of_range("Pixel coordinates out of range");
    }

    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}


// Константная версия доступа к пикселю.
const Pixel& ImageBMP::at(
    std::uint32_t x,
    std::uint32_t y
) const {

    if (x >= width_ || y >= height_) {
        throw std::out_of_range("Pixel coordinates out of range");
    }

    return pixels_[static_cast<std::size_t>(y) * width_ + x];
}

// Получение ширины изображения
std::uint32_t ImageBMP::getWidth() const noexcept {
    return width_;
}

// Получение высоты изображения
std::uint32_t ImageBMP::getHeight() const noexcept {
    return height_;
}

// Получение глубины цвета
std::uint16_t ImageBMP::getBitsPerPixel() const noexcept {
    return bit_depth_;
}

// Получение пикселя
Pixel ImageBMP::getPixel(
    std::uint32_t x,
    std::uint32_t y
) const {
    return at(x, y);
}

// Изменение пикселя
void ImageBMP::setPixel(
    std::uint32_t x,
    std::uint32_t y,
    const Pixel& pixel
) {
    at(x, y) = pixel;
}