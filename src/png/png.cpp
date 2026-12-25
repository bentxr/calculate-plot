#include "png/png.hpp"

#include "png/pillow_png.hpp"

#include <zlib.h>

#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace calculate_plot::png {

namespace {

const std::string_view kSignature("\x89PNG\r\n\x1a\n", 8);

std::uint32_t getUint32(std::string_view bytes, std::size_t at) {
    std::uint32_t value = 0;
    for (int i = 0; i < 4; ++i) value = (value << 8) | static_cast<unsigned char>(bytes[at + i]);
    return value;
}

std::uint32_t crcOf(std::string_view bytes) {
    return static_cast<std::uint32_t>(crc32(0L, reinterpret_cast<const Bytef*>(bytes.data()), uInt(bytes.size())));
}

int paeth(int a, int b, int c) {
    const int p = a + b - c;
    const int pa = std::abs(p - a), pb = std::abs(p - b), pc = std::abs(p - c);
    if (pa <= pb && pa <= pc) return a;
    return pb <= pc ? b : c;
}

void fail(std::string* error, const std::string& message) {
    if (error) *error = message;
}

}  // namespace

std::string encodePng(const Image& image, const std::vector<std::pair<std::string, std::string>>& text) {
    // as Pillow saves an RGBA image (matplotlib saves its PNG files, and the images it embeds in SVG, with Pillow)
    return pillowSavePng(image.rgba.data(), image.width, image.height, 4, text);
}

namespace {

// A PNG file's header and its samples (a byte each, or 16 bits; palette indices as they are), row by row
struct Samples {
    int width = 0, height = 0, depth = 0, colourType = 0, channels = 0;
    bool interlaced = false;
    std::string palette, transparency;  // the PLTE and tRNS chunks
    std::string packed;                 // the IDAT chunks together
    std::vector<std::uint16_t> values;
};

// The chunks: false and why for a file that is damaged or of an unknown kind
bool readChunks(std::string_view file, Samples* out, std::string* error) {
    if (file.substr(0, 8) != kSignature) return fail(error, "not a PNG file (bad signature)"), false;
    std::size_t at = 8;
    bool seenHeader = false, seenEnd = false;
    while (at + 12 <= file.size()) {
        const std::uint32_t length = getUint32(file, at);
        if (length > file.size() - at - 12) return fail(error, "truncated chunk"), false;
        const std::string_view type = file.substr(at + 4, 4);
        const std::string_view data = file.substr(at + 8, length);
        if (crcOf(file.substr(at + 4, 4 + length)) != getUint32(file, at + 8 + length))
            return fail(error, "CRC mismatch in chunk " + std::string(type)), false;
        at += 12 + length;
        if (type == "IHDR") {
            if (length != 13) return fail(error, "bad IHDR"), false;
            const std::uint32_t width = getUint32(data, 0), height = getUint32(data, 4);
            const int depth = static_cast<unsigned char>(data[8]), colour = static_cast<unsigned char>(data[9]);
            out->channels = colour == 0 || colour == 3 ? 1 : colour == 2 ? 3 : colour == 4 ? 2 : colour == 6 ? 4 : 0;
            if (out->channels == 0) return fail(error, "unsupported colour type " + std::to_string(colour)), false;
            const bool small = depth == 1 || depth == 2 || depth == 4;
            if (!(depth == 8 || (depth == 16 && colour != 3) || (small && out->channels == 1)))
                return fail(error, "unsupported bit depth " + std::to_string(depth)), false;
            if (data[10] != 0 || data[11] != 0) return fail(error, "unknown compression or filter method"), false;
            if (data[12] != 0 && data[12] != 1) return fail(error, "unknown interlace method"), false;
            if (width == 0 || height == 0 || width > (1u << 16) || height > (1u << 16)) return fail(error, "unsupported image size"), false;
            out->width = int(width), out->height = int(height), out->depth = depth, out->colourType = colour;
            out->interlaced = data[12] == 1;
            seenHeader = true;
        } else if (type == "IDAT") {
            out->packed.append(data);
        } else if (type == "PLTE") {
            out->palette = std::string(data);
        } else if (type == "tRNS") {
            out->transparency = std::string(data);
        } else if (type == "IEND") {
            seenEnd = true;
            break;
        } else if ((type[0] & 0x20) == 0) {  // an unknown critical chunk
            return fail(error, "unsupported critical chunk " + std::string(type)), false;
        }
    }
    if (!seenHeader || !seenEnd) return fail(error, "truncated file (missing IHDR or IEND)"), false;
    return true;
}

// The image data inflated, its row filters undone and its passes put together
bool readValues(Samples* image, std::string* error) {
    struct Pass {
        int x0, y0, dx, dy;
    };
    static const std::vector<Pass> whole{{0, 0, 1, 1}};
    static const std::vector<Pass> adam7{{0, 0, 8, 8}, {4, 0, 8, 8}, {0, 4, 4, 8}, {2, 0, 4, 4}, {0, 2, 2, 4}, {1, 0, 2, 2}, {0, 1, 1, 2}};
    const std::vector<Pass>& passes = image->interlaced ? adam7 : whole;
    const std::size_t channels = std::size_t(image->channels), depth = std::size_t(image->depth);
    const auto columns = [&](const Pass& p) { return std::size_t((image->width - p.x0 + p.dx - 1) / p.dx); };
    const auto rows = [&](const Pass& p) { return std::size_t((image->height - p.y0 + p.dy - 1) / p.dy); };
    const auto stride = [&](std::size_t cols) { return (cols * channels * depth + 7) / 8; };
    std::size_t total = 0;
    for (const Pass& p : passes)
        if (columns(p) > 0 && rows(p) > 0) total += (stride(columns(p)) + 1) * rows(p);
    // (deflate packs at most 1032 to 1: a header that promises more than the data can hold is not believed)
    if (total / 1032 > image->packed.size()) return fail(error, "damaged image data"), false;
    std::string raw(total, '\0');
    uLongf rawSize = uLongf(raw.size());
    if (uncompress(reinterpret_cast<Bytef*>(raw.data()), &rawSize, reinterpret_cast<const Bytef*>(image->packed.data()),
                   uLong(image->packed.size())) != Z_OK ||
        rawSize != raw.size())
        return fail(error, "damaged image data"), false;
    image->packed.clear();
    image->values.assign(std::size_t(image->width) * std::size_t(image->height) * channels, 0);
    const std::size_t before = std::max<std::size_t>(1, channels * depth / 8);  // the bytes to the pixel on the left
    auto* row = reinterpret_cast<unsigned char*>(raw.data());
    for (const Pass& p : passes) {
        const std::size_t cols = columns(p), length = stride(cols);
        if (cols == 0) continue;
        const unsigned char* above = nullptr;
        for (std::size_t r = 0; r < rows(p); ++r) {
            const int type = *row++;
            if (type > 4) return fail(error, "unknown row filter"), false;
            for (std::size_t i = 0; i < length; ++i) {
                const int a = i >= before ? row[i - before] : 0;
                const int b = above ? above[i] : 0;
                const int c = above && i >= before ? above[i - before] : 0;
                const int predictor = type == 1 ? a : type == 2 ? b : type == 3 ? (a + b) / 2 : type == 4 ? paeth(a, b, c) : 0;
                row[i] = static_cast<unsigned char>(row[i] + predictor);
            }
            const std::size_t y = std::size_t(p.y0) + r * std::size_t(p.dy);
            for (std::size_t i = 0; i < cols * channels; ++i) {
                std::uint16_t v = 0;
                if (depth == 8) v = row[i];
                else if (depth == 16) v = std::uint16_t(row[2 * i] << 8 | row[2 * i + 1]);
                else v = std::uint16_t(row[i * depth / 8] >> (8 - depth - i * depth % 8) & ((1 << depth) - 1));
                const std::size_t x = std::size_t(p.x0) + i / channels * std::size_t(p.dx);
                image->values[(y * std::size_t(image->width) + x) * channels + i % channels] = v;
            }
            above = row;
            row += length;
        }
    }
    return true;
}

}  // namespace

std::optional<FloatImage> readPng(std::string_view file, std::string* error) {
    Samples in;
    if (!readChunks(file, &in, error) || !readValues(&in, error)) return std::nullopt;
    FloatImage out;
    out.width = in.width, out.height = in.height;
    const std::size_t n = std::size_t(in.width) * std::size_t(in.height);
    if (in.colourType == 0) {  // grey: of its own depth
        out.channels = 1;
        const float most = float((1 << in.depth) - 1);
        for (std::uint16_t v : in.values) out.data.push_back(float(v) / most);
        return out;
    }
    const auto byte = [&](std::uint16_t v) { return float(in.depth == 16 ? v >> 8 : v) / 255.0f; };
    out.channels = in.colourType == 2 ? 3 : 4;
    out.data.reserve(n * std::size_t(out.channels));
    if (in.colourType == 2 || in.colourType == 6) {
        for (std::uint16_t v : in.values) out.data.push_back(byte(v));
    } else if (in.colourType == 4) {
        for (std::size_t i = 0; i < n; ++i) {
            out.data.insert(out.data.end(), 3, byte(in.values[2 * i]));
            out.data.push_back(byte(in.values[2 * i + 1]));
        }
    } else {
        for (std::uint16_t v : in.values) {
            if (std::size_t(v) * 3 + 2 >= in.palette.size()) return fail(error, "a colour is not in the palette"), std::nullopt;
            for (std::size_t k = 0; k < 3; ++k) out.data.push_back(float(static_cast<unsigned char>(in.palette[std::size_t(v) * 3 + k])) / 255.0f);
            out.data.push_back(v < in.transparency.size() ? float(static_cast<unsigned char>(in.transparency[v])) / 255.0f : 1.0f);
        }
    }
    return out;
}

std::optional<Image> decodePng(std::string_view file, std::string* error) {
    Samples in;
    if (!readChunks(file, &in, error)) return std::nullopt;
    if (in.depth != 8) return fail(error, "unsupported bit depth " + std::to_string(in.depth)), std::nullopt;
    if (in.colourType == 3) return fail(error, "unsupported colour type 3"), std::nullopt;
    if (in.interlaced) return fail(error, "interlaced images are not supported"), std::nullopt;
    if (!readValues(&in, error)) return std::nullopt;
    const int width = in.width, height = in.height, channels = in.channels;
    Image image{width, height, std::vector<unsigned char>(std::size_t(width) * height * 4)};
    for (std::size_t i = 0, n = std::size_t(width) * height; i < n; ++i) {
        const std::uint16_t* p = in.values.data() + i * std::size_t(channels);
        unsigned char* q = image.rgba.data() + i * 4;
        const auto at = [&](int c) { return static_cast<unsigned char>(p[c]); };
        const bool grey = channels < 3;
        q[0] = at(0), q[1] = at(grey ? 0 : 1), q[2] = at(grey ? 0 : 2);
        q[3] = channels == 2 ? at(1) : channels == 4 ? at(3) : 255;
    }
    return image;
}

}  // namespace calculate_plot::png
