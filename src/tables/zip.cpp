#include "tables/zip.hpp"

#include <zlib.h>

#include <utility>

namespace calculate_plot::tables {

namespace {

const std::string_view kLocal("PK\x03\x04", 4), kCentral("PK\x01\x02", 4), kEnd("PK\x05\x06", 4);
constexpr std::size_t kLocalSize = 30, kCentralSize = 46, kEndSize = 22, kMostEntries = 65535;
constexpr std::uint32_t kDate1980 = 0x00210000;  // time and date: 1980-01-01 00:00

void put(std::string* out, std::uint32_t value, int bytes) {
    for (int i = 0; i < bytes; ++i) out->push_back(char(value >> (8 * i)));
}

std::uint32_t number(std::string_view s, std::size_t at, int bytes) {
    std::uint32_t v = 0;
    for (int i = 0; i < bytes; ++i) v |= std::uint32_t(static_cast<unsigned char>(s[at + std::size_t(i)])) << (8 * i);
    return v;
}

std::uint32_t checksumOf(std::string_view s) { return std::uint32_t(crc32(0, reinterpret_cast<const Bytef*>(s.data()), uInt(s.size()))); }

// Without zlib's own header (a negative window), as zip files have it
std::string deflated(std::string_view s) {
    z_stream z{};
    deflateInit2(&z, 1, Z_DEFLATED, -MAX_WBITS, MAX_MEM_LEVEL, Z_DEFAULT_STRATEGY);
    std::string out(deflateBound(&z, uLong(s.size())), '\0');
    z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(s.data()));
    z.avail_in = uInt(s.size());
    z.next_out = reinterpret_cast<Bytef*>(out.data());
    z.avail_out = uInt(out.size());
    deflate(&z, Z_FINISH);
    out.resize(z.total_out);
    deflateEnd(&z);
    return out;
}

// Exactly `size` bytes, or false
bool inflated(std::string_view s, std::size_t size, std::string* out) {
    out->assign(size + 1, '\0');  // (one more, to see that there is no more)
    z_stream z{};
    if (inflateInit2(&z, -MAX_WBITS) != Z_OK) return false;
    z.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(s.data()));
    z.avail_in = uInt(s.size());
    z.next_out = reinterpret_cast<Bytef*>(out->data());
    z.avail_out = uInt(out->size());
    const int status = inflate(&z, Z_FINISH);
    const bool whole = status == Z_STREAM_END && z.total_out == size && z.avail_in == 0;
    inflateEnd(&z);
    out->resize(size);
    return whole;
}

}  // namespace

bool ZipWriter::add(const std::string& name, std::string_view contents) {
    if (entries_ == kMostEntries || contents.size() > kMostInArchive - contents_ || name.size() > 65535) return false;
    std::string compressed = deflated(contents);
    const bool smaller = compressed.size() < contents.size();
    const std::string_view stored = smaller ? std::string_view(compressed) : contents;

    std::string common;  // what both headers have
    put(&common, 20, 2);  // the version that reads it, 2.0
    put(&common, 1 << 11, 2);  // the name is UTF-8
    put(&common, smaller ? 8 : 0, 2);
    put(&common, kDate1980, 4);
    put(&common, checksumOf(contents), 4);
    put(&common, std::uint32_t(stored.size()), 4);
    put(&common, std::uint32_t(contents.size()), 4);
    put(&common, std::uint32_t(name.size()), 2);
    put(&common, 0, 2);  // no extra field

    directory_ += kCentral;
    put(&directory_, 20, 2);
    directory_ += common;
    directory_.append(2 + 2 + 2 + 4, '\0');  // no comment, the first disk, no attributes
    put(&directory_, std::uint32_t(archive_.size()), 4);
    directory_ += name;

    archive_ += kLocal;
    archive_ += common;
    archive_ += name;
    archive_ += stored;
    contents_ += contents.size();
    ++entries_;
    return true;
}

std::string ZipWriter::finish() {
    std::string out = std::move(archive_);
    const std::uint32_t directoryAt = std::uint32_t(out.size());
    out += directory_;
    out += kEnd;
    put(&out, 0, 4);
    put(&out, std::uint32_t(entries_), 2);
    put(&out, std::uint32_t(entries_), 2);
    put(&out, std::uint32_t(directory_.size()), 4);
    put(&out, directoryAt, 4);
    put(&out, 0, 2);
    *this = ZipWriter();
    return out;
}

bool ZipReader::open(std::string_view s, std::string* error) {
    entries_.clear();
    const auto fail = [&](const std::string& message) { return entries_.clear(), *error = message, false; };
    // the end record: the last one whose comment reaches the end of the file
    std::size_t end = s.npos;
    if (s.size() >= kEndSize)
        for (std::size_t at = s.size() - kEndSize, last = at > 65535 ? at - 65535 : 0; end == s.npos; --at) {
            if (s.substr(at, 4) == kEnd && at + kEndSize + number(s, at + 20, 2) == s.size()) end = at;
            if (at == last) break;
        }
    if (end == s.npos) return fail("this is not a zip archive");
    if (number(s, end + 4, 2) != 0 || number(s, end + 6, 2) != 0 || number(s, end + 8, 2) != number(s, end + 10, 2)) return fail("the archive is one of several parts");
    const std::uint64_t directorySize = number(s, end + 12, 4), directoryAt = number(s, end + 16, 4);
    if (directoryAt + directorySize != end) return fail("the archive is damaged");

    std::size_t at = std::size_t(directoryAt);
    std::uint64_t total = 0;
    for (std::uint32_t left = number(s, end + 10, 2); left > 0; --left) {
        if (end - at < kCentralSize || s.substr(at, 4) != kCentral) return fail("the archive is damaged");
        const std::uint32_t flags = number(s, at + 8, 2), method = number(s, at + 10, 2), compressed = number(s, at + 20, 4);
        const std::size_t nameSize = number(s, at + 28, 2), rest = nameSize + number(s, at + 30, 2) + number(s, at + 32, 2);
        const std::size_t local = number(s, at + 42, 4);
        if (end - at - kCentralSize < rest) return fail("the archive is damaged");
        Entry e;
        e.name = s.substr(at + kCentralSize, nameSize);
        e.checksum = number(s, at + 16, 4);
        e.size = number(s, at + 24, 4);
        e.deflated = method == 8;
        at += kCentralSize + rest;
        if (flags & 1) return fail("the archive is encrypted");
        if (method != 0 && method != 8) return fail("'" + std::string(e.name) + "' in the archive is compressed in a way that is not supported");
        if ((total += e.size) > kMostInArchive) return fail("the archive holds too much");
        // (the sizes in the local header may be 0: they are after the contents then)
        if (local > directoryAt || directoryAt - local < kLocalSize || s.substr(local, 4) != kLocal) return fail("the archive is damaged");
        const std::size_t begin = local + kLocalSize + number(s, local + 26, 2) + number(s, local + 28, 2);
        if (begin > directoryAt || directoryAt - begin < compressed) return fail("the archive is damaged");
        e.compressed = s.substr(begin, compressed);
        if (!entries_.emplace(e.name, e).second) return fail("the archive has two entries '" + std::string(e.name) + "'");
    }
    if (at != end) return fail("the archive is damaged");
    return true;
}

bool ZipReader::size(std::string_view name, std::uint64_t* bytes) const {
    const auto e = entries_.find(name);
    if (e == entries_.end()) return false;
    *bytes = e->second.size;
    return true;
}

bool ZipReader::read(std::string_view name, std::string* contents, std::string* error) const {
    const auto found = entries_.find(name);
    if (found == entries_.end()) return *error = "the archive has no '" + std::string(name) + "'", false;
    const Entry& e = found->second;
    bool whole = true;
    if (e.deflated) whole = inflated(e.compressed, e.size, contents);
    else contents->assign(e.compressed);
    if (!whole || contents->size() != e.size || checksumOf(*contents) != e.checksum) return *error = "'" + std::string(name) + "' in the archive is damaged", false;
    return true;
}

}  // namespace calculate_plot::tables
