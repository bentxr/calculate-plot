// Snappy's and LZ4's formats are read here, by their descriptions (google/snappy's format_description.txt, lz4's
// lz4_Block_format.md and lz4_Frame_format.md); the others by their own libraries.
#include "tables/codecs.hpp"

#include "calculate-plot/tables.hpp"

#include <brotli/decode.h>
#include <zstd.h>

#include <cstdint>
#include <cstring>

namespace calculate_plot::tables {

namespace {

std::uint64_t littleEndian(std::string_view bytes, std::size_t at, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v |= std::uint64_t(static_cast<unsigned char>(bytes[at + i])) << (8 * i);
    return v;
}

// The output, which never grows over its size. Both formats copy from what they have written.
class Output {
public:
    explicit Output(std::size_t size) : size_(size) { out_.reserve(size); }
    bool literal(std::string_view bytes) {
        if (bytes.size() > size_ - out_.size()) return false;
        out_ += bytes;
        return true;
    }
    bool copy(std::size_t offset, std::size_t length) {
        if (offset == 0 || offset > out_.size() || length > size_ - out_.size()) return false;
        if (offset >= length) {
            out_.append(out_, out_.size() - offset, length);
            return true;
        }
        for (; length > 0; --length) out_ += out_[out_.size() - offset];  // (what it copies may be its own beginning)
        return true;
    }
    std::size_t size() const { return out_.size(); }
    std::string take() { return std::move(out_); }

private:
    std::string out_;
    std::size_t size_;
};

bool snappy(std::string_view in, std::size_t size, Output* out) {
    std::size_t at = 0;
    std::uint64_t told = 0;
    for (int shift = 0;; shift += 7) {
        if (at == in.size() || shift > 28) return false;
        const unsigned char c = static_cast<unsigned char>(in[at++]);
        told |= std::uint64_t(c & 0x7F) << shift;
        if (c < 0x80) break;
    }
    if (told != size) return false;
    while (at < in.size()) {
        const unsigned tag = static_cast<unsigned char>(in[at++]), kind = tag & 3;
        const std::size_t more = kind == 0 ? (tag >> 2 >= 60 ? (tag >> 2) - 59 : 0) : kind == 3 ? 4 : kind;
        if (in.size() - at < more) return false;
        const std::uint64_t number = littleEndian(in, at, more);
        at += more;
        if (kind == 0) {
            const std::uint64_t length = (more ? number : tag >> 2) + 1;
            if (length > in.size() - at || !out->literal(in.substr(at, std::size_t(length)))) return false;
            at += std::size_t(length);
        } else if (kind == 1) {
            if (!out->copy(std::size_t((tag >> 5) << 8 | number), (tag >> 2 & 7) + 4)) return false;
        } else if (!out->copy(std::size_t(number), (tag >> 2) + 1)) return false;
    }
    return true;
}

bool lz4Block(std::string_view in, Output* out) {
    std::size_t at = 0;
    const auto length = [&](std::size_t* n) {  // 15 says that more follows, and 255 too
        if (*n < 15) return true;
        for (;;) {
            if (at == in.size()) return false;
            const unsigned char c = static_cast<unsigned char>(in[at++]);
            *n += c;
            if (c != 255) return true;
        }
    };
    while (at < in.size()) {
        const unsigned token = static_cast<unsigned char>(in[at++]);
        std::size_t literals = token >> 4, match = token & 15;
        if (!length(&literals) || literals > in.size() - at || !out->literal(in.substr(at, literals))) return false;
        at += literals;
        if (at == in.size()) return true;  // (the last sequence is only literals)
        if (in.size() - at < 2) return false;
        const std::size_t offset = std::size_t(littleEndian(in, at, 2));
        at += 2;
        if (!length(&match) || !out->copy(offset, match + 4)) return false;
    }
    return out->size() == 0 && in.empty();
}

// (its checksums are passed over)
bool lz4Frame(std::string_view in, Output* out) {
    if (in.size() < 7 || littleEndian(in, 0, 4) != 0x184D2204) return false;
    const unsigned flags = static_cast<unsigned char>(in[4]);
    if (flags >> 6 != 1 || (flags & 1)) return false;  // another version, or with a dictionary
    std::size_t at = 4 + 2 + (flags & 8 ? 8 : 0) + 1;
    for (;;) {
        if (at > in.size() || in.size() - at < 4) return false;
        const std::uint32_t head = std::uint32_t(littleEndian(in, at, 4)), length = head & 0x7FFFFFFF;
        at += 4;
        if (head == 0) return true;
        if (length > in.size() - at) return false;
        const std::string_view block = in.substr(at, length);
        if (head >> 31 ? !out->literal(block) : !lz4Block(block, out)) return false;
        at += length + (flags & 16 ? 4 : 0);
    }
}

// Blocks as Hadoop writes them: the size of what follows once it is decompressed, that of the block, and the block
bool lz4Hadoop(std::string_view in, Output* out) {
    const auto size = [&](std::size_t at) { return std::size_t(littleEndian(in, at + 3, 1) | littleEndian(in, at + 2, 1) << 8 | littleEndian(in, at + 1, 1) << 16 | littleEndian(in, at, 1) << 24); };
    while (!in.empty()) {
        if (in.size() < 8) return false;
        const std::size_t before = out->size(), whole = size(0), length = size(4);
        if (length > in.size() - 8 || !lz4Block(in.substr(8, length), out) || out->size() - before != whole) return false;
        in.remove_prefix(8 + length);
    }
    return true;
}

}  // namespace

std::optional<std::string> decompressed(Codec codec, std::string_view bytes, std::size_t size) {
    if (codec == Codec::Gzip) {
        std::string none;
        auto out = decompress(bytes, &none, size);
        return out && out->size() == size ? std::move(out) : std::nullopt;
    }
    if (codec == Codec::Zstandard || codec == Codec::Brotli) {
        std::string out(size, '\0');
        std::size_t got = size;
        if (codec == Codec::Zstandard) got = ZSTD_decompress(out.data(), size, bytes.data(), bytes.size());  // (an error is a number larger than any size)
        else if (BrotliDecoderDecompress(bytes.size(), reinterpret_cast<const std::uint8_t*>(bytes.data()), &got, reinterpret_cast<std::uint8_t*>(out.data())) != BROTLI_DECODER_RESULT_SUCCESS) return std::nullopt;
        return got == size ? std::optional<std::string>(std::move(out)) : std::nullopt;
    }
    const auto with = [&](auto&& read) -> std::optional<std::string> {
        Output out(size);
        return read(&out) && out.size() == size ? std::optional<std::string>(out.take()) : std::nullopt;
    };
    switch (codec) {
    case Codec::Snappy: return with([&](Output* out) { return snappy(bytes, size, out); });
    case Codec::Lz4Block: return with([&](Output* out) { return lz4Block(bytes, out); });
    case Codec::Lz4Frame: return with([&](Output* out) { return lz4Frame(bytes, out); });
    case Codec::Lz4Hadoop: {  // (some programs wrote only the block under that name)
        auto out = with([&](Output* o) { return lz4Hadoop(bytes, o); });
        return out ? std::move(out) : with([&](Output* o) { return lz4Block(bytes, o); });
    }
    default: return bytes.size() == size ? std::optional<std::string>(bytes) : std::nullopt;
    }
}

}  // namespace calculate_plot::tables
