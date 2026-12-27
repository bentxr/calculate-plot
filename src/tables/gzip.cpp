#include "calculate-plot/tables.hpp"

#include <zlib.h>

#include <algorithm>
#include <limits>

namespace calculate_plot {

bool isCompressed(std::string_view bytes) { return bytes.substr(0, 3) == "\x1F\x8B\x08"; }

std::optional<std::string> decompress(std::string_view bytes, std::string* error, std::size_t most) {
    if (!isCompressed(bytes)) return *error = "this is not a file compressed with gzip", std::nullopt;
    z_stream z{};
    if (inflateInit2(&z, 16 + MAX_WBITS) != Z_OK) return *error = "there is not enough memory", std::nullopt;  // (16: gzip's header)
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
        if (status == Z_BUF_ERROR) return *error = "the compressed file is cut short", std::nullopt;
        if (status == Z_MEM_ERROR) return *error = "there is not enough memory", std::nullopt;
        if (status != Z_OK && status != Z_STREAM_END) return *error = "the compressed file is damaged", std::nullopt;
        const std::size_t made = sizeof buffer - z.avail_out;
        if (made > most - out.size()) return *error = "it is too large once decompressed", std::nullopt;
        out.append(buffer, made);
        if (status != Z_STREAM_END) continue;
        // another part, or what is left over (tapes are filled with zeros), which gzip leaves out too
        const std::string_view rest = bytes.substr(used - z.avail_in);
        if (!isCompressed(rest)) return out;
        inflateReset(&z);
    }
}

}  // namespace calculate_plot
