// Parquet files (apache/parquet-format 2.11): their columns that have one value, or none, in each row.
#include "tables/codecs.hpp"
#include "tables/column_builder.hpp"
#include "tables/file_tables.hpp"
#include "tables/text_file.hpp"
#include "tables/thrift.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace calculate_plot::tables {

namespace {

constexpr std::uint64_t kMostCells = std::uint64_t(1) << 28, kCellsOfAnyFile = std::uint64_t(1) << 24;
constexpr std::int64_t kLargestPage = std::int64_t(1) << 29;
constexpr std::size_t kMostColumns = 20000;

enum Physical { Boolean, Int32, Int64, Int96, Float, Double, ByteArray, FixedBytes };
enum Encoding { Plain = 0, PlainDictionary = 2, Rle = 3, BitPacked = 4, DeltaBinaryPacked = 5, DeltaLengthByteArray = 6, DeltaByteArray = 7, RleDictionary = 8, ByteStreamSplit = 9 };

struct Leaf {
    std::string name;
    std::string form;         // its type, for a note
    int physical = -1;
    std::int64_t length = 0;  // of FixedBytes
    ValueType values;
    std::uint32_t deepest = 0;  // the level of a value that is there: how many of what it is within may be missing, and it
    std::size_t chunk = 0;    // its place in each row group
};

struct Chunk {
    int physical = -1;
    Codec codec = Codec::None;
    bool known = true;  // the codec
    std::int64_t values = -1, data = -1, dictionary = 0, size = 0;
};
struct RowGroup {
    std::vector<Chunk> chunks;
    std::int64_t rows = 0;
};

struct File {
    std::string_view bytes;
    std::vector<Leaf> leaves;
    std::vector<RowGroup> groups;
    std::vector<Parameter> parameters;
    std::string schema;  // of Arrow, when the program that wrote it left one
    std::uint64_t rows = 0;
};

// An element of the schema, which is a tree written from its root, each one before its children
struct Element {
    std::string name;
    int type = -1, repetition = 0, converted = -1, logical = 0;
    std::int64_t length = 0, children = 0, scale = 0;
    bool adjusted = false, isSigned = true;
    int unit = 0;  // of a time: 1 millis, 2 micros, 3 nanos
};

Element readElement(ThriftReader* t) {
    Element e;
    t->structure([&](int id, int type) {
        if (id == 4 && type == ThriftReader::Binary) return e.name = textOf(t->binary()), true;
        if (id == 10 && type == ThriftReader::Struct) {
            t->structure([&](int which, int kind) {
                if (kind != ThriftReader::Struct) return false;
                e.logical = which;
                t->structure([&](int part, int partType) {
                    if (which == 5 && part == 1 && partType == ThriftReader::I32) return e.scale = t->integer(), true;
                    if (which == 10 && part == 2 && (partType == ThriftReader::True || partType == ThriftReader::False)) return e.isSigned = partType == ThriftReader::True, true;
                    if ((which == 7 || which == 8) && part == 2 && partType == ThriftReader::Struct) return t->structure([&](int u, int) { return e.unit = u, false; }), true;
                    return false;
                });
                return true;
            });
            return true;
        }
        if (type != ThriftReader::I32) return false;
        const std::int64_t v = t->integer();
        if (id == 1) e.type = int(v);
        else if (id == 2) e.length = v;
        else if (id == 3) e.repetition = int(v);
        else if (id == 5) e.children = v;
        else if (id == 6) e.converted = int(v);
        else if (id == 7 && e.logical == 0) e.scale = v;
        return true;
    });
    return e;
}

const char* const kPhysical[] = {"BOOLEAN", "INT32", "INT64", "INT96", "FLOAT", "DOUBLE", "BYTE_ARRAY", "FIXED_LEN_BYTE_ARRAY"};
const char* const kLogical[] = {"", "STRING", "MAP", "LIST", "ENUM", "DECIMAL", "DATE", "TIME", "TIMESTAMP", "", "INTEGER", "UNKNOWN", "JSON", "BSON", "UUID", "FLOAT16", "VARIANT", "GEOMETRY", "GEOGRAPHY", "FILE", "FINITE_VECTOR"};

// The kind of a leaf by its logical type, or by the older converted type
void understand(const Element& e, Leaf* leaf) {
    int logical = e.logical, unit = e.unit;
    bool isSigned = e.isSigned;
    if (logical == 0) {
        switch (e.converted) {
        case 0: logical = 1; break;
        case 4: logical = 4; break;
        case 5: logical = 5; break;
        case 6: logical = 6; break;
        case 7: case 8: logical = 7, unit = e.converted - 6; break;
        case 9: case 10: logical = 8, unit = e.converted - 8; break;
        case 11: case 12: case 13: case 14: logical = 10, isSigned = false; break;
        case 15: case 16: case 17: case 18: logical = 10; break;
        case 19: logical = 12; break;
        case 20: logical = 13; break;
        case 21: logical = 17; break;  // (an interval: no more a column than a shape is)
        default: break;
        }
    }
    leaf->physical = e.type, leaf->length = e.type == FixedBytes ? e.length : 0;
    leaf->form = logical > 0 && logical < int(std::size(kLogical)) && *kLogical[logical] ? kLogical[logical] : e.type >= 0 && e.type < int(std::size(kPhysical)) ? kPhysical[e.type] : "?";
    if (e.converted == 21) leaf->form = "INTERVAL";
    leaf->values.scale = int(std::clamp<std::int64_t>(e.scale, -400, 400));
    leaf->values.unit = unit == 1 ? 1000000 : unit == 2 ? 1000 : 1;
    const bool integer = e.type == Int32 || e.type == Int64, bytes = e.type == ByteArray || e.type == FixedBytes;
    if (e.type == FixedBytes && (e.length < 1 || e.length > kLargestPage)) return;
    switch (logical) {
    case 0:
        if (e.type == Boolean) leaf->values.kind = Kind::Boolean;
        else if (integer) leaf->values.kind = Kind::Integer;
        else if (e.type == Int96) leaf->values.kind = Kind::Timestamp;
        else if (e.type == Float || e.type == Double) leaf->values.kind = Kind::Real;
        else if (bytes) leaf->values.kind = Kind::Bytes;
        return;
    case 1: case 4: case 12: leaf->values.kind = bytes ? Kind::Text : Kind::Unreadable; return;
    case 5: leaf->values.kind = integer || bytes ? Kind::Decimal : Kind::Unreadable; return;
    case 6: leaf->values.kind = e.type == Int32 ? Kind::Date : Kind::Unreadable; return;
    case 7: leaf->values.kind = integer ? Kind::Duration : Kind::Unreadable; return;
    case 8: leaf->values.kind = e.type == Int64 ? Kind::Timestamp : Kind::Unreadable; return;
    case 10: leaf->values.kind = integer ? isSigned ? Kind::Integer : Kind::Unsigned : Kind::Unreadable; return;
    case 11: leaf->values.kind = integer ? Kind::Integer : e.type == Boolean ? Kind::Boolean : bytes ? Kind::Text : Kind::Real; return;  // (every value is missing)
    case 14: leaf->values.kind = e.type == FixedBytes && e.length == 16 ? Kind::Uuid : Kind::Unreadable; return;
    case 15: leaf->values.kind = e.type == FixedBytes && e.length == 2 ? Kind::Half : Kind::Unreadable; return;
    default: return;
    }
}

bool readSchema(const std::vector<Element>& all, std::vector<Leaf>* out) {
    struct Level {
        std::string name;
        std::int64_t left;
        std::uint32_t deepest;
        bool repeated;  // it, or something that it is within, may be there several times
    };
    if (all.empty() || all[0].type >= 0) return false;
    std::vector<Level> within{{"", all[0].children, 0, false}};
    std::size_t chunk = 0;
    for (std::size_t i = 1; i < all.size(); ++i) {
        while (!within.empty() && within.back().left == 0) within.pop_back();
        if (within.empty() || within.size() > 64) return false;
        Level& above = within.back();
        --above.left;
        const Element& e = all[i];
        const std::string name = above.name + (above.name.empty() ? "" : ".") + e.name;
        const Level here{above.repeated ? above.name : name, e.children, above.deepest + (e.repetition == 1), above.repeated || e.repetition == 2};
        if (e.type < 0) {
            if (e.children <= 0) return false;
            // (what is within a list goes by the list's name)
            within.push_back({here.repeated && !above.repeated && !above.name.empty() ? above.name : here.name, here.left, here.deepest, here.repeated});
            continue;
        }
        Leaf leaf;
        leaf.name = here.repeated ? (above.name.empty() ? e.name : above.name) : name;
        leaf.deepest = here.deepest, leaf.chunk = chunk++;
        understand(e, &leaf);
        if (here.repeated) {
            if (!out->empty() && out->back().values.kind == Kind::Unreadable && out->back().form == "LIST" && out->back().name == leaf.name) continue;  // (a map has two)
            leaf.values.kind = Kind::Unreadable, leaf.form = "LIST";
        }
        out->push_back(std::move(leaf));
        if (out->size() > kMostColumns) return false;
    }
    return std::all_of(within.begin(), within.end(), [](const Level& l) { return l.left == 0; });
}

Chunk readChunk(ThriftReader* t) {
    Chunk c;
    t->structure([&](int id, int type) {
        if (id == 1) return c.known = false;  // (its data are in another file)
        if (id != 3 || type != ThriftReader::Struct) return false;
        t->structure([&](int part, int partType) {
            if (partType != ThriftReader::I32 && partType != ThriftReader::I64) return false;
            const std::int64_t v = t->integer();
            if (part == 1) c.physical = int(v);
            else if (part == 4) {
                static const Codec codecs[] = {Codec::None, Codec::Snappy, Codec::Gzip, Codec::None, Codec::Brotli, Codec::Lz4Hadoop, Codec::Zstandard, Codec::Lz4Block};
                c.known = c.known && v >= 0 && v <= 7 && v != 3;
                if (c.known) c.codec = codecs[v];
            } else if (part == 5) c.values = v;
            else if (part == 7) c.size = v;
            else if (part == 9) c.data = v;
            else if (part == 11) c.dictionary = v;
            return true;
        });
        return true;
    });
    return c;
}

bool open(std::string_view bytes, File* out, std::string* why) {
    out->bytes = bytes;
    const auto fail = [&](const char* text) { return *why = std::string("this Parquet file is ") + text, false; };
    if (bytes.size() < 12 || bytes.substr(bytes.size() - 4) == "PARE") return fail(bytes.size() < 12 ? "cut short" : "encrypted");
    if (bytes.substr(bytes.size() - 4) != "PAR1") return fail("cut short: it has no end");
    std::uint32_t length = 0;
    for (int i = 3; i >= 0; --i) length = length << 8 | static_cast<unsigned char>(bytes[bytes.size() - 8 + std::size_t(i)]);
    if (length > bytes.size() - 12) return fail("damaged: its description is not whole");
    ThriftReader t(bytes.substr(bytes.size() - 8 - length, length));
    std::vector<Element> schema;
    bool encrypted = false;
    std::int64_t rows = -1;
    t.structure([&](int id, int type) {
        if (id == 2 && type == ThriftReader::List) return t.list([&](int) { schema.push_back(readElement(&t)); }), true;
        if (id == 3 && type == ThriftReader::I64) return rows = t.integer(), true;
        if (id == 4 && type == ThriftReader::List)
            return t.list([&](int) {
                RowGroup g;
                t.structure([&](int part, int partType) {
                    if (part == 1 && partType == ThriftReader::List) return t.list([&](int) { g.chunks.push_back(readChunk(&t)); }), true;
                    if (part == 3 && partType == ThriftReader::I64) return g.rows = t.integer(), true;
                    return false;
                });
                out->groups.push_back(std::move(g));
            }), true;
        if (id == 5 && type == ThriftReader::List)
            return t.list([&](int) {
                Parameter p;
                t.structure([&](int part, int partType) {
                    if (partType != ThriftReader::Binary || part > 2) return false;
                    return (part == 1 ? p.name : p.value) = textOf(t.binary()), true;
                });
                // (what programs write for themselves of the columns' types is no news of the table)
                if (p.name == "ARROW:schema") out->schema = std::move(p.value);
                else if (p.name != "pandas") out->parameters.push_back(std::move(p));
            }), true;
        if (id == 8) encrypted = true;
        return false;
    });
    if (encrypted) return fail("encrypted");
    if (!t.good() || rows < 0 || !readSchema(schema, &out->leaves)) return fail("damaged: its description cannot be read");
    std::size_t leaves = 0;
    for (std::size_t i = 1; i < schema.size(); ++i) leaves += schema[i].type >= 0;
    for (const RowGroup& g : out->groups) {
        if (g.rows < 0 || g.chunks.size() != leaves || std::uint64_t(g.rows) > std::uint64_t(rows) - out->rows) return fail("damaged: its parts do not agree");
        out->rows += std::uint64_t(g.rows);
    }
    if (out->rows != std::uint64_t(rows)) return fail("damaged: its parts do not agree");
    return !out->leaves.empty() || fail("damaged: it has no columns");
}

std::uint64_t littleEndian(const char* p, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v |= std::uint64_t(static_cast<unsigned char>(p[i])) << (8 * i);
    return v;
}

bool readVariable(std::string_view* from, std::uint64_t* value) {
    *value = 0;
    for (int shift = 0; shift < 64; shift += 7) {
        if (from->empty()) return false;
        const unsigned b = static_cast<unsigned char>(from->front());
        from->remove_prefix(1);
        *value |= std::uint64_t(b & 0x7F) << shift;
        if (b < 0x80) return true;
    }
    return false;
}

// `count` numbers of `width` bits (64 at most) one after another, from the lowest bit of each byte; false when there are not so many
template <class F>
bool unpack(std::string_view* from, unsigned width, std::size_t count, const F& give) {
    const std::uint64_t size = (std::uint64_t(count) * width + 7) / 8;
    if (size > from->size()) return false;
    const char* p = from->data();
    unsigned have = 0;
    std::uint64_t bits = 0;
    for (std::size_t i = 0; i < count; ++i) {
        std::uint64_t v = bits;
        unsigned got = have;
        if (got < width) {
            std::uint64_t next = 0;
            while (got < width) {
                next = static_cast<unsigned char>(*p++);
                v |= next << got, got += 8;
            }
            bits = got - width ? next >> (8 - (got - width)) : 0;
        } else bits = width ? bits >> width : bits;
        have = got - width;
        give(width == 64 ? v : v & ((std::uint64_t(1) << width) - 1));
    }
    from->remove_prefix(std::size_t(size));
    return true;
}

// Runs of a number repeated, and of numbers of `width` bits: `count` in all (the last run may have more)
bool readRuns(std::string_view from, unsigned width, std::size_t count, std::vector<std::uint32_t>* out) {
    out->clear();
    out->reserve(count);
    while (out->size() < count) {
        std::uint64_t head = 0;
        if (!readVariable(&from, &head)) return false;
        const std::size_t left = count - out->size();
        if (head & 1) {
            const std::uint64_t many = std::min<std::uint64_t>(head >> 1, left / 8 + 1) * 8;
            const std::size_t used = std::min<std::size_t>(std::size_t(many), left);
            std::string_view run = from;
            if (used == 0 || !unpack(&run, width, used, [&](std::uint64_t v) { out->push_back(std::uint32_t(v)); })) return false;
            from.remove_prefix(std::min<std::size_t>(from.size(), std::size_t(many) * width / 8));
        } else {
            const std::size_t size = (width + 7) / 8;
            if (from.size() < size || head == 0) return false;
            out->insert(out->end(), std::size_t(std::min<std::uint64_t>(head >> 1, left)), std::uint32_t(littleEndian(from.data(), size)));
            from.remove_prefix(size);
        }
    }
    return true;
}

// The values of a page or of a dictionary, in the one that their type uses
struct Values {
    std::vector<std::int64_t> integers;  // Boolean, Int32, Int64, and Int96 as nanoseconds
    std::vector<double> reals;
    std::vector<std::string_view> texts;  // within `held`, or the bytes that were given
    std::string held;
    std::vector<bool> none;  // of an Int96 that nanoseconds cannot hold; empty when each one can be

    std::size_t size() const { return integers.size() + reals.size() + texts.size(); }
};

// DELTA_BINARY_PACKED: `count` numbers; their arithmetic wraps
bool readDeltas(std::string_view* from, std::size_t count, bool narrow, std::vector<std::int64_t>* out) {
    std::uint64_t block = 0, parts = 0, total = 0, zigzag = 0;
    if (!readVariable(from, &block) || !readVariable(from, &parts) || !readVariable(from, &total) || !readVariable(from, &zigzag)) return false;
    if (total != count || parts == 0 || parts > 4096 || block == 0 || block > (1 << 20) || block % parts != 0) return false;
    const auto plain = [](std::uint64_t v) { return v >> 1 ^ (~(v & 1) + 1); };
    const auto keep = [&](std::uint64_t v) { out->push_back(narrow ? std::int64_t(std::int32_t(std::uint32_t(v))) : std::int64_t(v)); };
    std::uint64_t last = plain(zigzag);
    const std::size_t each = std::size_t(block / parts);
    if (count == 0) return true;
    out->reserve(std::min<std::size_t>(count, from->size() * 8 + 1));
    keep(last);
    while (out->size() < count) {
        if (!readVariable(from, &zigzag) || from->size() < parts) return false;
        const std::uint64_t least = plain(zigzag);
        const std::string_view widths = from->substr(0, std::size_t(parts));
        from->remove_prefix(std::size_t(parts));
        for (std::size_t i = 0; i < parts && out->size() < count; ++i) {
            const unsigned width = static_cast<unsigned char>(widths[i]);
            std::string_view part = *from;
            if (width > 64 || !unpack(&part, width, std::min(each, count - out->size()), [&](std::uint64_t v) { keep(last += least + v); })) return false;
            const std::size_t size = (each * width + 7) / 8;
            from->remove_prefix(std::min(from->size(), size));  // (the end of the last one may be left out)
        }
    }
    return true;
}

bool readLengths(std::string_view* from, std::size_t count, std::vector<std::int64_t>* out, std::uint64_t* sum) {
    if (!readDeltas(from, count, true, out)) return false;
    *sum = 0;
    for (const std::int64_t n : *out) {
        if (n < 0) return false;
        *sum += std::uint64_t(n);
    }
    return true;
}

double realOf(const char* p, int physical) {
    if (physical == Float) {
        const std::uint32_t b = std::uint32_t(littleEndian(p, 4));
        float v;
        std::memcpy(&v, &b, 4);
        return v;
    }
    const std::uint64_t b = littleEndian(p, 8);
    double v;
    std::memcpy(&v, &b, 8);
    return v;
}

// `count` values of the encodings that hold them one by one
bool readValues(const Leaf& leaf, int encoding, std::string_view from, std::size_t count, Values* out) {
    const int physical = leaf.physical;
    const std::size_t width = physical == Int32 || physical == Float ? 4 : physical == Int64 || physical == Double ? 8 : physical == Int96 ? 12 : physical == FixedBytes ? std::size_t(leaf.length) : 0;
    if (encoding == Plain && physical == Boolean) return out->integers.reserve(count), unpack(&from, 1, count, [&](std::uint64_t v) { out->integers.push_back(std::int64_t(v)); });
    if (encoding == Rle && physical == Boolean) {
        std::vector<std::uint32_t> bits;
        if (from.size() < 4 || littleEndian(from.data(), 4) > from.size() - 4 || !readRuns(from.substr(4, std::size_t(littleEndian(from.data(), 4))), 1, count, &bits)) return false;
        out->integers.assign(bits.begin(), bits.end());
        return true;
    }
    if (encoding == Plain && physical == ByteArray) {
        out->texts.reserve(std::min(count, from.size() / 4));
        for (std::size_t i = 0; i < count; ++i) {
            if (from.size() < 4) return false;
            const std::size_t length = std::size_t(littleEndian(from.data(), 4));
            if (length > from.size() - 4) return false;
            out->texts.push_back(from.substr(4, length));
            from.remove_prefix(4 + length);
        }
        return true;
    }
    if (encoding == ByteStreamSplit && width != 0 && physical != Int96) {  // the first bytes of all, then the second ones...
        if (count > from.size() / width) return false;
        out->held.resize(count * width);
        for (std::size_t b = 0; b < width; ++b)
            for (std::size_t i = 0; i < count; ++i) out->held[i * width + b] = from[b * count + i];
        from = out->held, encoding = Plain;
    }
    if (encoding == Plain && width != 0) {
        if (count > from.size() / width) return false;
        const char* p = from.data();
        for (std::size_t i = 0; i < count; ++i, p += width) {
            if (physical == Int32) out->integers.push_back(std::int32_t(std::uint32_t(littleEndian(p, 4))));
            else if (physical == Int64) out->integers.push_back(std::int64_t(littleEndian(p, 8)));
            else if (physical == FixedBytes) out->texts.push_back(from.substr(i * width, width));
            else if (physical != Int96) out->reals.push_back(realOf(p, physical));
            else {  // the nanoseconds of the day, and the Julian day
                std::int64_t v = 0;
                const bool fits = !__builtin_mul_overflow(std::int64_t(littleEndian(p + 8, 4)) - 2440588, std::int64_t(86400) * 1000000000, &v) && !__builtin_add_overflow(v, std::int64_t(littleEndian(p, 8)), &v);
                if (!fits) out->none.resize(count), out->none[i] = true, v = 0;
                out->integers.push_back(v);
            }
        }
        return true;
    }
    if (encoding == DeltaBinaryPacked && (physical == Int32 || physical == Int64)) return readDeltas(&from, count, physical == Int32, &out->integers);
    std::vector<std::int64_t> lengths, shared;
    std::uint64_t sum = 0;
    if (encoding == DeltaLengthByteArray && physical == ByteArray) {
        if (!readLengths(&from, count, &lengths, &sum) || sum > from.size()) return false;
        for (const std::int64_t n : lengths) out->texts.push_back(from.substr(0, std::size_t(n))), from.remove_prefix(std::size_t(n));
        return true;
    }
    if (encoding == DeltaByteArray && (physical == ByteArray || physical == FixedBytes)) {  // the beginning that each shares with the one before it
        std::uint64_t whole = 0;
        if (!readLengths(&from, count, &shared, &whole) || !readLengths(&from, count, &lengths, &sum) || sum > from.size() || whole + sum > std::uint64_t(kLargestPage)) return false;
        out->held.reserve(std::size_t(whole + sum));  // (so that what points within it stays there)
        std::string_view before;
        for (std::size_t i = 0; i < count; ++i) {
            const std::size_t same = std::size_t(shared[i]), more = std::size_t(lengths[i]), at = out->held.size();
            if (same > before.size() || (physical == FixedBytes && same + more != width)) return false;
            out->held.append(before.substr(0, same)).append(from.substr(0, more));
            from.remove_prefix(more);
            out->texts.push_back(before = std::string_view(out->held).substr(at));
        }
        return true;
    }
    return false;
}

void add(const Leaf& leaf, const Values& v, std::size_t i, ColumnBuilder* out) {
    if (!v.texts.empty()) out->add(v.texts[i]);
    else if (!v.reals.empty()) out->add(v.reals[i]);
    else if (!v.none.empty() && v.none[i]) out->addOutOfRange("");
    else out->add(leaf.physical == Int32 && leaf.values.kind == Kind::Unsigned ? std::int64_t(std::uint32_t(v.integers[i])) : v.integers[i]);
}

struct Page {
    int type = -1, encoding = -1, levels = Rle;
    std::int64_t whole = -1, size = -1, values = -1, nulls = -1, definitions = 0, repetitions = 0;
    bool compressed = true;
};

bool readPageHeader(std::string_view bytes, std::size_t* length, Page* p) {
    ThriftReader t(bytes);
    t.structure([&](int id, int type) {
        if (type == ThriftReader::I32 && id <= 3) {
            const std::int64_t v = t.integer();
            (id == 1 ? p->values : id == 2 ? p->whole : p->size) = v;
            if (id == 1) p->type = int(v), p->values = -1;
            return true;
        }
        if (type != ThriftReader::Struct || (id != 5 && id != 7 && id != 8)) return false;
        t.structure([&](int part, int partType) {
            if (id == 8 && part == 7 && (partType == ThriftReader::True || partType == ThriftReader::False)) return p->compressed = partType == ThriftReader::True, true;
            if (partType != ThriftReader::I32) return false;
            const std::int64_t v = t.integer();
            if (part == 1) p->values = v;
            else if (id == 8) {
                if (part == 2) p->nulls = v;
                else if (part == 4) p->encoding = int(v);
                else if (part == 5) p->definitions = v;
                else if (part == 6) p->repetitions = v;
            } else if (part == 2) p->encoding = int(v);
            else if (part == 3 && id == 5) p->levels = int(v);
            return true;
        });
        return true;
    });
    *length = t.at();
    return t.good() && p->whole >= 0 && p->size >= 0 && p->whole <= kLargestPage;
}

using GoesOn = std::function<bool(std::size_t rows)>;

// The first `rows` values of a chunk. False with the reason, or with "" when it was stopped.
bool readColumn(const File& file, const Leaf& leaf, const Chunk& chunk, std::size_t rows, const GoesOn& goesOn, ColumnBuilder* out, std::string* why) {
    const auto fail = [&](const std::string& text) { return *why = "column '" + leaf.name + "' of this Parquet file " + text, false; };
    if (!chunk.known) return fail("is compressed in a way that is not read, or is in another file");
    if (chunk.physical != leaf.physical) return fail("is damaged: its type is not the one that was said");
    std::int64_t at = chunk.dictionary > 0 && chunk.dictionary < chunk.data ? chunk.dictionary : chunk.data;
    if (at < 4 || at > std::int64_t(file.bytes.size())) return fail("is damaged: its data are not in the file");
    std::string_view left = file.bytes.substr(std::size_t(at));
    Values dictionary;
    std::string dictionaryPage;
    bool hasDictionary = false;
    std::vector<std::uint32_t> levels, places;
    for (std::size_t done = 0; done < rows;) {
        Page p;
        std::size_t length = 0;
        if (!readPageHeader(left, &length, &p) || std::uint64_t(p.size) > left.size() - length) return fail("is damaged, or the file is cut short");
        std::string_view body = left.substr(length, std::size_t(p.size)), before;
        left.remove_prefix(length + std::size_t(p.size));
        if (p.type != 0 && p.type != 2 && p.type != 3) continue;
        if (p.type == 3) {  // (its levels stand before what is compressed)
            const std::int64_t both = p.definitions + p.repetitions;
            if (p.definitions < 0 || p.repetitions < 0 || both > std::int64_t(body.size()) || both > p.whole) return fail("is damaged: a page does not agree with itself");
            before = body.substr(std::size_t(p.repetitions), std::size_t(p.definitions));
            body.remove_prefix(std::size_t(both)), p.whole -= both;
        }
        std::string storage;
        if (chunk.codec != Codec::None && p.compressed && !(p.type == 3 && body.empty())) {
            auto whole = decompressed(chunk.codec, body, std::size_t(p.whole));
            if (!whole) return fail("is damaged: a page cannot be decompressed");
            storage = std::move(*whole), body = storage;
        }
        if (p.values < 0) return fail("is damaged: a page does not say how many values it has");
        const std::size_t count = std::size_t(p.values);
        if (p.type == 2) {
            if (hasDictionary || (p.encoding != Plain && p.encoding != PlainDictionary)) return fail("is damaged: it has more than a dictionary, or a strange one");
            dictionaryPage = std::move(storage);
            if (!dictionaryPage.empty()) body = dictionaryPage;
            if (count > body.size() * 8 || !readValues(leaf, Plain, body, count, &dictionary)) return fail("is damaged: its dictionary cannot be read");
            hasDictionary = true;
            continue;
        }
        if (count > rows - done && count > std::uint64_t(chunk.values)) return fail("is damaged: it has more values than rows");
        // Which rows have a value
        std::size_t there = count;
        if (leaf.deepest > 0) {
            unsigned width = 0;
            while (leaf.deepest >> width) ++width;
            bool read = false;
            if (p.type == 3) read = readRuns(before, width, count, &levels);
            else if (p.levels == Rle && body.size() >= 4 && littleEndian(body.data(), 4) <= body.size() - 4) {
                const std::size_t size = std::size_t(littleEndian(body.data(), 4));
                read = readRuns(body.substr(4, size), width, count, &levels);
                body.remove_prefix(4 + size);
            } else if (p.levels == BitPacked && (std::uint64_t(count) * width + 7) / 8 <= body.size()) {  // (from the highest bit, unlike all others)
                levels.clear();
                for (std::uint64_t bit = 0; bit < std::uint64_t(count) * width;) {
                    std::uint32_t v = 0;
                    for (unsigned k = 0; k < width; ++k, ++bit) v = v << 1 | (static_cast<unsigned char>(body[std::size_t(bit / 8)]) >> (7 - bit % 8) & 1);
                    levels.push_back(v);
                }
                body.remove_prefix(std::size_t((std::uint64_t(count) * width + 7) / 8));
                read = true;
            }
            if (!read) return fail("is damaged: it does not say which values are missing");
            there = std::size_t(std::count(levels.begin(), levels.end(), leaf.deepest));
        }
        Values page;
        const bool byPlace = p.encoding == PlainDictionary || p.encoding == RleDictionary;
        if (byPlace && there > 0) {
            if (!hasDictionary) return fail("is damaged: its dictionary is missing");
            const unsigned width = body.empty() ? 255 : static_cast<unsigned char>(body[0]);
            if (width > 32 || !readRuns(body.substr(1), width, there, &places)) return fail("is damaged: a page cannot be read");
            for (const std::uint32_t place : places)
                if (place >= dictionary.size()) return fail("is damaged: a value is not in its dictionary");
        } else if (there > 0) {
            if (p.encoding < 0 || p.encoding == BitPacked || p.encoding > ByteStreamSplit) return fail("is written in an encoding that is not read (" + std::to_string(p.encoding) + ")");
            if (!readValues(leaf, p.encoding, body, there, &page) || page.size() < there) return fail("is damaged: a page cannot be read");
        }
        const std::size_t wanted = std::min(count, rows - done);
        for (std::size_t row = 0, next = 0; row < wanted; ++row) {
            if (leaf.deepest > 0 && levels[row] != leaf.deepest) {
                out->column.appendMissing();
                continue;
            }
            byPlace ? add(leaf, dictionary, places[next], out) : add(leaf, page, next, out);
            ++next;
        }
        done += wanted;
        if (!goesOn(done)) return *why = "", false;
    }
    return true;
}

std::optional<Table> tableOf(const File& file, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    std::vector<std::string_view> given;
    for (const Leaf& leaf : file.leaves) given.push_back(leaf.name);
    const std::vector<std::string> names = columnNames(given, given.size());
    const std::size_t rows = std::size_t(std::min<std::uint64_t>(file.rows, most));
    const ReadOptions::ColumnChoice asItIs;
    const auto choice = [&](std::size_t c) -> const ReadOptions::ColumnChoice& { return c < options.columns.size() ? options.columns[c] : asItIs; };
    std::uint64_t wanted = 0, done = 0;
    for (std::size_t c = 0; c < file.leaves.size(); ++c) wanted += !choice(c).skip && file.leaves[c].values.kind != Kind::Unreadable;
    if (wanted > 0 && file.rows > std::min<std::uint64_t>(kMostCells, kCellsOfAnyFile + 256 * std::uint64_t(file.bytes.size())) / wanted) return *error = "the table is too large", std::nullopt;
    Table out;
    std::string none;
    for (std::size_t c = 0; c < file.leaves.size(); ++c) {
        const Leaf& leaf = file.leaves[c];
        if (choice(c).skip) continue;
        ColumnBuilder b(leaf.values);
        if (leaf.values.kind != Kind::Unreadable) {
            for (const RowGroup& g : file.groups) {
                const std::size_t before = b.column.size();
                const std::size_t here = std::size_t(std::min<std::uint64_t>(std::uint64_t(g.rows), rows - before));
                if (here == 0) continue;
                const GoesOn goesOn = [&](std::size_t read) { return !options.progress || options.progress((double(done) + double(before + read) / double(rows)) / double(wanted)); };
                if (!readColumn(file, leaf, g.chunks[leaf.chunk], here, goesOn, &b, error)) return std::nullopt;
            }
            ++done;
        }
        b.note.column = names[c];
        if (leaf.values.kind == Kind::Unreadable || b.holdsBytes()) {
            ImportNote note;
            note.kind = ImportNote::Kind::LeftOut, note.column = names[c], note.count = std::size_t(file.rows), note.example = leaf.form;
            notes->push_back(std::move(note));
            continue;
        }
        if (choice(c).type) chooseType(&b.column, *choice(c).type, [](std::size_t row) { return row + 1; }, &b.note);
        if (b.note.count > 0) notes->push_back(std::move(b.note));
        out.addColumn(names[c], std::move(b.column), &none);
    }
    out.parameters = file.parameters;
    if (!file.schema.empty()) describeByArrow(file.schema, &out);  // (the units, which Parquet has no place for)
    return out;
}

}  // namespace

std::optional<std::vector<TableInFile>> tablesInParquet(std::string_view bytes, std::size_t sampleRows, std::string* error) {
    File file;
    if (!open(bytes, &file, error)) return std::nullopt;
    std::vector<ImportNote> none;
    auto sample = tableOf(file, sampleRows, ReadOptions(), &none, error);
    if (!sample) return std::nullopt;
    TableInFile one;
    one.header = true;
    one.sample = std::move(*sample);
    one.more = file.rows > sampleRows;
    std::vector<TableInFile> out;
    out.push_back(std::move(one));
    return out;
}

std::optional<Table> readParquet(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    File file;
    if (!open(bytes, &file, error)) return std::nullopt;
    if (which > 0) return *error = "the file has no such table", std::nullopt;
    return tableOf(file, std::numeric_limits<std::size_t>::max(), options, notes, error);
}

}  // namespace calculate_plot::tables
