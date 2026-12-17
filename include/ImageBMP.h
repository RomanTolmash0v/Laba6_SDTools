// include/ImageBMP.h
#pragma once

#include <cstdint>
#include <string>
#include <vector>

struct Pixel {
    std::uint8_t r{};
    std::uint8_t g{};
    std::uint8_t b{};
};

class ImageBMP {
public:
    ImageBMP() = default;

    ImageBMP(std::uint32_t width, std::uint32_t height,
             Pixel fill = {});

    void load(const std::string& filename);
    void save(const std::string& filename) const;

    std::uint32_t width() const noexcept { return width_; }
    std::uint32_t height() const noexcept { return height_; }
    std::uint16_t bit_depth() const noexcept { return bit_depth_; }

    bool empty() const noexcept { return pixels_.empty(); }

    Pixel& at(std::uint32_t x, std::uint32_t y);
    const Pixel& at(std::uint32_t x, std::uint32_t y) const;

private:
    std::uint32_t width_{};
    std::uint32_t height_{};
    std::uint16_t bit_depth_{24};

    std::vector<Pixel> pixels_;
};