#include "calculate-plot/tables.hpp"

#include <zlib.h>

#include <algorithm>
#include <limits>

namespace calculate_plot {

namespace {

std::optional<std::string> inflated(std::string_view bytes, bool gzip, std::string* error, std::size_t most);

}  // namespace

bool isCompressed(std::string_view bytes) { return bytes.substr(0, 3) == "\x1F\x8B\x08"; }

std::optional<std::string> decompress(std::string_view bytes, std::string* error, std::size_t most) {
    if (!isCompressed(bytes)) return *error = "this is not a file compressed with gzip", std::nullopt;
    return inflated(bytes, true, error, most);
}

std::optional<std::string> inflateZlib(std::string_view bytes, std::string* error, std::size_t most) { return inflated(bytes, false, error, most); }

std::string deflateZlib(std::string_view bytes) {
    std::string out;
    z_stream z{};
    if (deflateInit(&z, Z_BEST_COMPRESSION) != Z_OK) return out;
    char buffer[1 << 14];
    std::size_t used = 0;
    int status = Z_OK;
    while (status == Z_OK) {
        if (z.avail_in == 0) {
            const std::string_view piece = bytes.substr(used, std::size_t(1) << 30);
            z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(piece.data())), z.avail_in = uInt(piece.size());
            used += piece.size();
        }
        z.next_out = reinterpret_cast<Bytef*>(buffer), z.avail_out = sizeof buffer;
        status = deflate(&z, used == bytes.size() ? Z_FINISH : Z_NO_FLUSH);
        out.append(buffer, sizeof buffer - z.avail_out);
    }
    deflateEnd(&z);
    return status == Z_STREAM_END ? out : std::string();
}

namespace {

std::optional<std::string> inflated(std::string_view bytes, bool gzip, std::string* error, std::size_t most) {
    z_stream z{};
    if (inflateInit2(&z, (gzip ? 16 : 0) + MAX_WBITS) != Z_OK) return *error = "there is not enough memory", std::nullopt;  // (16: gzip's header)
    struct End {
        z_stream* z;
        ~End() { inflateEnd(z); }
    } end{&z};
    constexpr std::size_t kPiece = std::numeric_limits<uInt>::max();
    std::string out;
    std::size_t used = 0;
    const auto refill = [&] {
        const std::string_view piece = bytes.substr(used, kPiece);
        z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(piece.data()));  // (zlib does not write there)
        z.avail_in = uInt(piece.size());
        used += piece.size();
    };
    refill();
    char buffer[1 << 16];
    while (true) {
        if (z.avail_in == 0) refill();
        z.next_out = reinterpret_cast<Bytef*>(buffer), z.avail_out = sizeof buffer;
        const int status = inflate(&z, Z_NO_FLUSH);
        if (status == Z_BUF_ERROR) return *error = gzip ? "the compressed file is cut short" : "the compressed data are cut short", std::nullopt;
        if (status == Z_MEM_ERROR) return *error = "there is not enough memory", std::nullopt;
        if (status != Z_OK && status != Z_STREAM_END) return *error = gzip ? "the compressed file is damaged" : "the compressed data are damaged", std::nullopt;
        const std::size_t made = sizeof buffer - z.avail_out;
        if (made > most - out.size()) return *error = "it is too large once decompressed", std::nullopt;
        out.append(buffer, made);
        if (status != Z_STREAM_END) continue;
        // another part, or what is left over (tapes are filled with zeros), which gzip leaves out too
        const std::string_view rest = bytes.substr(used - z.avail_in);
        if (!gzip) return rest.empty() ? std::optional<std::string>(out) : (*error = "there is something after the compressed data", std::nullopt);
        if (!isCompressed(rest)) return out;
        inflateReset(&z);
    }
}

}  // namespace

}  // namespace calculate_plot
