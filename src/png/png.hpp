#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace calculate_plot::png {

// An 8-bit RGBA image, rows top to bottom, 4 bytes per pixel (straight, not premultiplied alpha).
struct Image {
    int width = 0;
    int height = 0;
    std::vector<unsigned char> rgba;
};

// A PNG file (8-bit RGBA, not interlaced) with the given tEXt chunks (keyword, Latin-1 text).
std::string encodePng(const Image& image, const std::vector<std::pair<std::string, std::string>>& text);

// Reads 8-bit, non-interlaced PNGs: RGBA, RGB, grey and grey+alpha (converted to RGBA). Checks
// every CRC and the zlib stream; anything else is refused with a reason in *error.
std::optional<Image> decodePng(std::string_view file, std::string* error);

// The samples of a PNG file of any kind (every colour type and bit depth, interlaced too) as matplotlib's imread gives
// them: from 0 to 1 in float32. Grey has one channel; a palette and grey with alpha give RGBA; 16-bit colours keep their
// upper 8 bits, as in Pillow. Rows top to bottom.
struct FloatImage {
    int width = 0, height = 0, channels = 0;  // channels: 1, 3 or 4
    std::vector<float> data;
};
std::optional<FloatImage> readPng(std::string_view file, std::string* error);

}  // namespace calculate_plot::png
