#include "ImageBMP.h"

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>

namespace {

int failures = 0;

#define CHECK(condition)                                                        \
    do {                                                                        \
        if (!(condition)) {                                                     \
            std::cerr << "FAILED: " << #condition << " at " << __FILE__         \
                      << ":" << __LINE__ << '\n';                               \
            ++failures;                                                         \
        }                                                                       \
    } while (false)

std::filesystem::path temporary_file(const std::string& name) {
    static int counter = 0;
    return std::filesystem::temp_directory_path() /
           ("laba6_sdtools_" + name + "_" + std::to_string(++counter) +
            ".bmp");
}

void write_u16(std::ostream& output, std::uint16_t value) {
    const char bytes[] = {
        static_cast<char>(value & 0xff),
        static_cast<char>((value >> 8) & 0xff)
    };
    output.write(bytes, sizeof(bytes));
}

void write_u32(std::ostream& output, std::uint32_t value) {
    const char bytes[] = {
        static_cast<char>(value & 0xff),
        static_cast<char>((value >> 8) & 0xff),
        static_cast<char>((value >> 16) & 0xff),
        static_cast<char>((value >> 24) & 0xff)
    };
    output.write(bytes, sizeof(bytes));
}

void write_i32(std::ostream& output, std::int32_t value) {
    write_u32(output, static_cast<std::uint32_t>(value));
}

void test_default_constructor() {
    ImageBMP image;

    CHECK(image.empty());
    CHECK(image.width() == 0);
    CHECK(image.height() == 0);
    CHECK(image.bit_depth() == 24);
}

void test_sized_constructor_and_pixel_access() {
    const Pixel fill{12, 34, 56};
    ImageBMP image(3, 2, fill);

    CHECK(!image.empty());
    CHECK(image.width() == 3);
    CHECK(image.height() == 2);

    for (std::uint32_t y = 0; y < 2; ++y) {
        for (std::uint32_t x = 0; x < 3; ++x) {
            CHECK(image.at(x, y).r == 12);
            CHECK(image.at(x, y).g == 34);
            CHECK(image.at(x, y).b == 56);
        }
    }

    image.at(1, 1) = Pixel{200, 150, 100};
    CHECK(image.at(1, 1).r == 200);
    CHECK(image.at(1, 1).g == 150);
    CHECK(image.at(1, 1).b == 100);

    bool threw = false;
    try {
        (void)image.at(3, 0);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        (void)image.at(0, 2);
    } catch (const std::out_of_range&) {
        threw = true;
    }
    CHECK(threw);
}

void test_invalid_constructor_dimensions() {
    bool threw_zero = false;
    try {
        ImageBMP image(0, 10);
        (void)image;
    } catch (const std::invalid_argument&) {
        threw_zero = true;
    }
    CHECK(threw_zero);

    bool threw_too_large = false;
    try {
        ImageBMP image(0xffffffff, 1);
        (void)image;
    } catch (const std::invalid_argument&) {
        threw_too_large = true;
    } catch (const std::length_error&) {
        threw_too_large = true;
    } catch (const std::bad_alloc&) {
        threw_too_large = true;
    }
    CHECK(threw_too_large);
}

void test_save_load_round_trip() {
    const std::filesystem::path file = temporary_file("round_trip");
    std::filesystem::remove(file);

    ImageBMP source(3, 2);
    source.at(0, 0) = Pixel{255, 0, 0};
    source.at(1, 0) = Pixel{0, 255, 0};
    source.at(2, 0) = Pixel{0, 0, 255};
    source.at(0, 1) = Pixel{10, 20, 30};
    source.at(1, 1) = Pixel{40, 50, 60};
    source.at(2, 1) = Pixel{70, 80, 90};

    source.save(file.string());

    ImageBMP loaded;
    loaded.load(file.string());

    CHECK(loaded.width() == 3);
    CHECK(loaded.height() == 2);
    CHECK(loaded.bit_depth() == 24);

    for (std::uint32_t y = 0; y < 2; ++y) {
        for (std::uint32_t x = 0; x < 3; ++x) {
            CHECK(loaded.at(x, y).r == source.at(x, y).r);
            CHECK(loaded.at(x, y).g == source.at(x, y).g);
            CHECK(loaded.at(x, y).b == source.at(x, y).b);
        }
    }

    std::filesystem::remove(file);
}

void test_load_top_down_bmp() {
    const std::filesystem::path file = temporary_file("top_down");
    std::filesystem::remove(file);

    std::ofstream output(file, std::ios::binary | std::ios::trunc);
    CHECK(output.is_open());

    // BITMAPFILEHEADER (14 байт)
    write_u16(output, 0x4d42);
    write_u32(output, 62);  // 54 (заголовки) + 8 (2 строки по 4 байта)
    write_u16(output, 0);
    write_u16(output, 0);
    write_u32(output, 54);

    // BITMAPINFOHEADER (40 байт)
    write_u32(output, 40);
    write_i32(output, 1);
    write_i32(output, -2);  // отрицательная высота: строки идут сверху вниз
    write_u16(output, 1);
    write_u16(output, 24);
    write_u32(output, 0);
    write_u32(output, 8);
    write_i32(output, 0);
    write_i32(output, 0);
    write_u32(output, 0);
    write_u32(output, 0);

    // Пиксели в порядке BGR, строка выровнена до 4 байт
    const char first_row[] = {0, 0, static_cast<char>(255), 0};
    const char second_row[] = {static_cast<char>(255), 0, 0, 0};
    output.write(first_row, sizeof(first_row));
    output.write(second_row, sizeof(second_row));
    output.close();

    ImageBMP image;
    image.load(file.string());

    CHECK(image.width() == 1);
    CHECK(image.height() == 2);
    CHECK(image.at(0, 0).r == 255);
    CHECK(image.at(0, 0).g == 0);
    CHECK(image.at(0, 0).b == 0);
    CHECK(image.at(0, 1).r == 0);
    CHECK(image.at(0, 1).g == 0);
    CHECK(image.at(0, 1).b == 255);

    std::filesystem::remove(file);
}

void test_load_errors() {
    const std::filesystem::path missing = temporary_file("missing");
    std::filesystem::remove(missing);

    bool threw_missing = false;
    try {
        ImageBMP image;
        image.load(missing.string());
    } catch (const std::runtime_error&) {
        threw_missing = true;
    }
    CHECK(threw_missing);

    const std::filesystem::path invalid = temporary_file("invalid");
    {
        std::ofstream output(invalid, std::ios::binary | std::ios::trunc);
        output << "not a bmp";
    }

    bool threw_invalid = false;
    try {
        ImageBMP image;
        image.load(invalid.string());
    } catch (const std::runtime_error&) {
        threw_invalid = true;
    }
    CHECK(threw_invalid);

    std::filesystem::remove(invalid);
}

void test_save_empty_image() {
    const std::filesystem::path file = temporary_file("empty_save");
    std::filesystem::remove(file);

    bool threw = false;
    try {
        ImageBMP image;
        image.save(file.string());
    } catch (const std::runtime_error&) {
        threw = true;
    }
    CHECK(threw);

    std::filesystem::remove(file);
}

} // namespace

int main() {
    test_default_constructor();
    test_sized_constructor_and_pixel_access();
    test_invalid_constructor_dimensions();
    test_save_load_round_trip();
    test_load_top_down_bmp();
    test_load_errors();
    test_save_empty_image();

    if (failures != 0) {
        std::cerr << failures << " test assertion(s) failed\n";
        return 1;
    }

    std::cout << "All ImageBMP tests passed\n";
    return 0;
}
