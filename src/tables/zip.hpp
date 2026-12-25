#pragma once
// Zip archives (PKWARE's APPNOTE) in memory, with stored and deflated entries, up to 1 GiB of contents.

#include <cstdint>
#include <map>
#include <string>
#include <string_view>

namespace calculate_plot::tables {

constexpr std::uint64_t kMostInArchive = std::uint64_t(1) << 30;  // bytes of all its entries

class ZipWriter {
public:
    // False when the archive cannot hold it (too many entries or too much in them); nothing is added then.
    bool add(const std::string& name, std::string_view contents);
    // The archive; the writer is empty afterwards. The same entries give the same bytes (their date is always 1980-01-01).
    std::string finish();

private:
    std::string archive_, directory_;
    std::uint64_t contents_ = 0;
    std::size_t entries_ = 0;
};

class ZipReader {
public:
    // The archive's directory. False, with the reason in *error, when `archive` (which must outlive the reader) is none, or
    // one of a kind not read here: encrypted, in parts, with other compressions, with two entries of one name.
    bool open(std::string_view archive, std::string* error);

    // The size of an entry's contents, as the directory says; false when there is no such entry.
    bool size(std::string_view name, std::uint64_t* bytes) const;
    // Its contents, checked against its size and checksum
    bool read(std::string_view name, std::string* contents, std::string* error) const;

private:
    struct Entry {
        std::string_view name;
        std::string_view compressed;
        std::uint32_t size = 0, checksum = 0;
        bool deflated = false;
    };
    std::map<std::string_view, Entry> entries_;
};

}  // namespace calculate_plot::tables
