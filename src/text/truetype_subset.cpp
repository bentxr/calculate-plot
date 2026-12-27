#include "text/truetype_subset.hpp"

#include FT_TRUETYPE_TABLES_H

#include <algorithm>
#include <cstdint>
#include <set>
#include <utility>

namespace calculate_plot::text {

namespace {

using Bytes = std::string;

// A big-endian number of `size` bytes; 0 past the end
std::uint32_t read(const Bytes& b, std::size_t at, int size) {
    if (at + std::size_t(size) > b.size()) return 0;
    std::uint32_t v = 0;
    for (std::size_t i = 0; i < std::size_t(size); ++i) v = v << 8 | static_cast<unsigned char>(b[at + i]);
    return v;
}

void put(Bytes& b, std::uint32_t v, int size) {
    for (int shift = 8 * (size - 1); shift >= 0; shift -= 8) b.push_back(static_cast<char>(v >> shift & 0xff));
}

void set(Bytes& b, std::size_t at, std::uint32_t v, int size) {
    Bytes n;
    put(n, v, size);
    if (at + n.size() <= b.size()) b.replace(at, n.size(), n);
}

void pad(Bytes& b) {
    while (b.size() % 4) b.push_back('\0');
}

Bytes table(FT_Face face, const char* tag) {
    FT_ULong length = 0;
    if (FT_Load_Sfnt_Table(face, read(tag, 0, 4), 0, nullptr, &length) || length == 0) return {};
    Bytes out(length, '\0');
    if (FT_Load_Sfnt_Table(face, read(tag, 0, 4), 0, reinterpret_cast<FT_Byte*>(out.data()), &length)) return {};
    return out;
}

std::uint32_t checksum(const Bytes& b) {
    std::uint32_t sum = 0;
    for (std::size_t i = 0; i < b.size(); i += 4) sum += read(b, i, 4);
    return sum;
}

// The glyphs a composite glyph is made of
std::vector<unsigned> components(const Bytes& glyph) {
    std::vector<unsigned> out;
    if (glyph.size() < 10 || !(read(glyph, 0, 2) & 0x8000)) return out;  // (its number of contours is negative)
    for (std::size_t at = 10; at + 4 <= glyph.size();) {
        const std::uint32_t flags = read(glyph, at, 2);
        out.push_back(read(glyph, at + 2, 2));
        at += 4 + (flags & 0x0001 ? 4 : 2);                                     // the offsets, as words or bytes
        at += flags & 0x0008 ? 2 : flags & 0x0040 ? 4 : flags & 0x0080 ? 8 : 0;  // one scale, two, or a matrix
        if (!(flags & 0x0020)) break;                                           // no more of them
    }
    return out;
}

}  // namespace

TrueTypeSubset trueTypeSubset(FT_Face face, const std::vector<unsigned>& glyphs) {
    TrueTypeSubset out;
    Bytes head = table(face, "head"), hhea = table(face, "hhea"), maxp = table(face, "maxp");
    const Bytes hmtx = table(face, "hmtx"), loca = table(face, "loca"), glyf = table(face, "glyf");
    if (head.size() < 54 || hhea.size() < 36 || maxp.size() < 6 || hmtx.empty() || loca.empty() || glyf.empty()) return out;

    const bool longOffsets = read(head, 50, 2) != 0;
    const unsigned count = read(maxp, 4, 2);
    const auto outline = [&](unsigned g) {
        const std::size_t begin = longOffsets ? read(loca, 4 * std::size_t(g), 4) : 2 * std::size_t(read(loca, 2 * std::size_t(g), 2));
        const std::size_t end = longOffsets ? read(loca, 4 * std::size_t(g) + 4, 4) : 2 * std::size_t(read(loca, 2 * std::size_t(g) + 2, 2));
        return begin < end && end <= glyf.size() ? glyf.substr(begin, end - begin) : Bytes();
    };
    std::set<unsigned> kept{0};
    std::vector<unsigned> pending(glyphs);
    while (!pending.empty()) {
        const unsigned g = pending.back();
        pending.pop_back();
        if (g >= count || (g != 0 && !kept.insert(g).second)) continue;
        for (const unsigned part : components(outline(g))) pending.push_back(part);
    }
    for (const unsigned part : components(outline(0)))
        if (part < count) kept.insert(part);

    const unsigned n = *kept.rbegin() + 1;  // the glyphs after the last one kept are left out
    const unsigned measured = std::max(1u, read(hhea, 34, 2));
    Bytes newLoca, newGlyf, newHmtx;
    std::vector<std::size_t> starts;
    for (unsigned g = 0; g < n; ++g) {
        put(newLoca, std::uint32_t(newGlyf.size()), 4);
        if (kept.count(g)) {
            starts.push_back(newGlyf.size());
            newGlyf += outline(g);
            pad(newGlyf);
        }
        // its advance (the last one given holds for those that follow) and its left side bearing
        put(newHmtx, read(hmtx, 4 * std::size_t(std::min(g, measured - 1)), 2), 2);
        put(newHmtx, read(hmtx, g < measured ? 4 * std::size_t(g) + 2 : 4 * std::size_t(measured) + 2 * std::size_t(g - measured), 2), 2);
    }
    put(newLoca, std::uint32_t(newGlyf.size()), 4);
    set(head, 8, 0, 4);   // the whole file's checksum, set at the end
    set(head, 50, 1, 2);  // offsets of 4 bytes
    set(hhea, 34, n, 2);
    set(maxp, 4, n, 2);

    std::vector<std::pair<std::string, Bytes>> tables;  // by tag, as the directory must have them
    for (const char* tag : {"cvt ", "fpgm"})
        if (Bytes t = table(face, tag); !t.empty()) tables.emplace_back(tag, std::move(t));
    tables.emplace_back("glyf", std::move(newGlyf));
    tables.emplace_back("head", std::move(head));
    tables.emplace_back("hhea", std::move(hhea));
    tables.emplace_back("hmtx", std::move(newHmtx));
    tables.emplace_back("loca", std::move(newLoca));
    tables.emplace_back("maxp", std::move(maxp));
    if (Bytes t = table(face, "prep"); !t.empty()) tables.emplace_back("prep", std::move(t));

    unsigned power = 1, exponent = 0;
    while (power * 2 <= tables.size()) power *= 2, ++exponent;
    put(out.data, 0x00010000, 4);
    put(out.data, std::uint32_t(tables.size()), 2);
    put(out.data, power * 16, 2);
    put(out.data, exponent, 2);
    put(out.data, std::uint32_t(tables.size()) * 16 - power * 16, 2);
    std::size_t offset = 12 + 16 * tables.size(), headAt = 0;
    for (auto& [tag, bytes] : tables) {
        const std::size_t length = bytes.size();
        pad(bytes);
        out.data += tag;
        put(out.data, checksum(bytes), 4);
        put(out.data, std::uint32_t(offset), 4);
        put(out.data, std::uint32_t(length), 4);
        out.breakpoints.push_back(offset);
        if (tag == "head") headAt = offset;
        if (tag == "glyf")
            for (const std::size_t start : starts) out.breakpoints.push_back(offset + start);
        offset += bytes.size();
    }
    for (const auto& t : tables) out.data += t.second;
    set(out.data, headAt + 8, 0xB1B0AFBAu - checksum(out.data), 4);
    out.breakpoints.push_back(out.data.size());
    std::sort(out.breakpoints.begin(), out.breakpoints.end());
    out.breakpoints.erase(std::unique(out.breakpoints.begin(), out.breakpoints.end()), out.breakpoints.end());
    return out;
}

}  // namespace calculate_plot::text
