// Arrow's file format (Apache Arrow, Columnar Format 1.5), which Feather files are, and the first version of Feather.
#include "support/base64.hpp"
#include "tables/codecs.hpp"
#include "tables/column_builder.hpp"
#include "tables/file_tables.hpp"
#include "tables/flatbuffer.hpp"
#include "tables/text_file.hpp"

#include <algorithm>
#include <cstring>
#include <limits>
#include <map>

namespace calculate_plot::tables {

namespace {

constexpr std::uint64_t kMostCells = std::uint64_t(1) << 28, kCellsOfAnyFile = std::uint64_t(1) << 24;
constexpr std::int64_t kLargestBuffer = std::int64_t(1) << 30;
constexpr std::size_t kMostFields = 20000;
constexpr int kDeepest = 64;
constexpr std::int32_t kMostParts = 256;  // values of a list of a fixed size that become columns of their own

// The types of a field, by their numbers in the schema
enum Type { Null = 1, Int = 2, FloatingPoint = 3, Binary = 4, Utf8 = 5, Bool = 6, Decimal = 7, Date = 8, Time = 9, Timestamp = 10, Interval = 11, List = 12, Struct = 13, Union = 14, FixedSizeBinary = 15,
            FixedSizeList = 16, Map = 17, Duration = 18, LargeBinary = 19, LargeUtf8 = 20, LargeList = 21, RunEndEncoded = 22, BinaryView = 23, Utf8View = 24, ListView = 25, LargeListView = 26 };
const char* const kNames[] = {"", "null", "int", "float", "binary", "string", "bool", "decimal", "date", "time", "timestamp", "interval", "list", "struct", "union", "fixed_size_binary",
                              "fixed_size_list", "map", "duration", "binary", "string", "list", "run_end_encoded", "binary", "string", "list", "list"};

constexpr std::int64_t kUnits[] = {1000000000, 1000000, 1000, 1};  // seconds, millis, micros, nanos

// How the values of a column stand in its buffers
struct Layout {
    enum How { Nothing, Bits, Numbers, Texts, Views } how = Nothing;
    unsigned width = 0;     // bytes of a number, of an offset, or of a value of a fixed size
    bool isSigned = true, isReal = false, isBytes = false, reversed = false;  // (a decimal has its lowest byte first)
    ValueType values;
};

struct Field {
    std::string name, form, unit, description;
    int type = 0;
    Layout layout;                  // of its values
    std::optional<std::int64_t> dictionary;  // the one that they are in, and then its buffers have
    Layout places;                           // their places there
    std::int64_t size = 0;          // of a list of a fixed size
    bool sparse = false;            // of a union
    std::vector<Field> children;
};

void readLayout(const FlatBuffer& b, std::size_t of, int type, Layout* l) {
    const auto set = [&](Layout::How how, unsigned width, Kind kind) { l->how = how, l->width = width, l->values.kind = kind; };
    const auto unit = [&](std::int16_t otherwise) { return kUnits[std::clamp<int>(b.number<std::int16_t>(of, 0, otherwise), 0, 3)]; };
    switch (type) {
    case Null: set(Layout::Nothing, 0, Kind::Real); return;
    case Bool: set(Layout::Bits, 0, Kind::Boolean); return;
    case Int: {
        const std::int32_t bits = b.number<std::int32_t>(of, 0);
        l->isSigned = b.number<std::uint8_t>(of, 1) != 0;
        if (bits == 8 || bits == 16 || bits == 32 || bits == 64) set(Layout::Numbers, unsigned(bits) / 8, l->isSigned ? Kind::Integer : Kind::Unsigned);
        return;
    }
    case FloatingPoint: {
        const int precision = std::clamp<int>(b.number<std::int16_t>(of, 0), 0, 2);
        set(Layout::Numbers, 2u << precision, precision == 0 ? Kind::Half : Kind::Real);
        l->isReal = precision > 0, l->isBytes = precision == 0;
        return;
    }
    case Decimal: {
        const std::int32_t bits = b.number<std::int32_t>(of, 2, 128);
        if (bits != 32 && bits != 64 && bits != 128 && bits != 256) return;
        set(Layout::Numbers, unsigned(bits) / 8, Kind::Decimal);
        l->isBytes = l->reversed = true;
        l->values.scale = std::clamp(b.number<std::int32_t>(of, 1), -400, 400);
        return;
    }
    case Date: {
        const bool days = b.number<std::int16_t>(of, 0, 1) == 0;
        set(Layout::Numbers, days ? 4 : 8, days ? Kind::Date : Kind::Timestamp);
        l->values.unit = 1000000;
        return;
    }
    case Time: {
        const std::int32_t bits = b.number<std::int32_t>(of, 1, 32);
        if (bits == 32 || bits == 64) set(Layout::Numbers, unsigned(bits) / 8, Kind::Duration);
        l->values.unit = unit(1);
        return;
    }
    case Timestamp: set(Layout::Numbers, 8, Kind::Timestamp), l->values.unit = unit(0); return;
    case Duration: set(Layout::Numbers, 8, Kind::Duration), l->values.unit = unit(1); return;
    case Utf8: set(Layout::Texts, 4, Kind::Text); return;
    case LargeUtf8: set(Layout::Texts, 8, Kind::Text); return;
    case Binary: set(Layout::Texts, 4, Kind::Bytes); return;
    case LargeBinary: set(Layout::Texts, 8, Kind::Bytes); return;
    case Utf8View: set(Layout::Views, 16, Kind::Text); return;
    case BinaryView: set(Layout::Views, 16, Kind::Bytes); return;
    case FixedSizeBinary: {
        const std::int32_t width = b.number<std::int32_t>(of, 0);
        if (width < 1) return;
        set(Layout::Numbers, unsigned(width), Kind::Bytes);
        l->isBytes = true, l->values.width = unsigned(width);
        return;
    }
    default: return;
    }
}

// What programs write of a column beside its type
void readNotes(const FlatBuffer& b, const FlatBuffer::Vector& pairs, Field* f) {
    for (std::size_t i = 0; i < pairs.size && b.good(); ++i) {
        const std::size_t pair = b.tableOf(pairs, i);
        const std::string_view key = b.text(pair, 0), value = b.text(pair, 1);
        if (key == "unit" || key == "units") f->unit = textOf(value);
        else if (key == "description" || key == "comment") f->description = textOf(value);
        else if (key == "ARROW:extension:name" && value == "arrow.uuid" && f->layout.width == 16 && f->type == FixedSizeBinary) f->layout.values.kind = Kind::Uuid;
    }
}

// The layout of the places in a dictionary of a field that has one
Layout placesOf(const FlatBuffer& b, std::size_t field) {
    Layout l;
    const std::size_t type = b.table(b.table(field, 4), 1);
    if (type) readLayout(b, type, Int, &l);
    else l.how = Layout::Numbers, l.width = 4, l.values.kind = Kind::Integer;
    return l;
}

// The number of fields read so far is in *count: a small file can have the same children everywhere
Field readField(const FlatBuffer& b, std::size_t at, int depth, std::size_t* count, bool* good) {
    Field f;
    if (++*count > kMostFields || depth > kDeepest) return *good = false, f;
    f.name = textOf(b.text(at, 0)), f.type = b.number<std::uint8_t>(at, 2);
    if (f.type < Null || f.type > LargeListView) return *good = false, f;
    f.form = kNames[f.type];
    const std::size_t of = b.table(at, 3);
    readLayout(b, of, f.type, &f.layout);
    if (f.type == FixedSizeList) f.size = b.number<std::int32_t>(of, 0);
    if (f.type == Union) f.sparse = b.number<std::int16_t>(of, 0) == 0;
    readNotes(b, b.vector(at, 6, 4), &f);
    const FlatBuffer::Vector children = b.vector(at, 5, 4);
    for (std::size_t i = 0; i < children.size && *good && b.good(); ++i) f.children.push_back(readField(b, b.tableOf(children, i), depth + 1, count, good));
    if (f.type == FixedSizeList && (f.size < 0 || f.children.size() != 1)) *good = false;
    if (f.type == RunEndEncoded && f.children.size() != 2) *good = false;
    if (const std::size_t dictionary = b.table(at, 4)) f.dictionary = b.number<std::int64_t>(dictionary, 0), f.places = placesOf(b, at);
    if (f.dictionary && f.places.how != Layout::Numbers) *good = false;
    return f;
}

// A message of the file: its own bytes, and those of its data
struct Message {
    std::string_view head, body;
};

bool readMessage(std::string_view bytes, std::uint64_t at, std::uint64_t head, std::uint64_t body, Message* out) {
    if (at > bytes.size() || head > bytes.size() - at || body > bytes.size() - at - head || head < 8) return false;
    std::string_view all = bytes.substr(std::size_t(at), std::size_t(head));
    out->body = bytes.substr(std::size_t(at + head), std::size_t(body));
    const FlatBuffer b(all);
    const std::size_t before = b.read<std::uint32_t>(0) == 0xFFFFFFFF ? 8 : 4;  // (files of before 2019 begin with the length alone)
    const std::uint32_t length = b.read<std::uint32_t>(before - 4);
    if (length > all.size() - before) return false;
    out->head = all.substr(before, length);
    return true;
}

// The buffers of a batch, taken one after another as its fields are walked through
class Batch {
public:
    Batch(const FlatBuffer& b, std::size_t batch, std::string_view body) : b_(b), body_(body) {
        rows = b.number<std::int64_t>(batch, 0);
        nodes_ = b.vector(batch, 1, 16), buffers_ = b.vector(batch, 2, 16), counts_ = b.vector(batch, 4, 8);
        if (const std::size_t c = b.table(batch, 3)) codec_ = b.number<std::int8_t>(c, 0) == 0 ? Codec::Lz4Frame : b.number<std::int8_t>(c, 0) == 1 ? Codec::Zstandard : (good = false, Codec::None), compressed_ = true;
        good = good && b.good() && rows >= 0;
    }
    std::int64_t rows = 0;
    bool good = true;

    // The rows of the next field
    std::int64_t node() {
        if (node_ >= nodes_.size) return good = false, 0;
        const std::int64_t n = b_.read<std::int64_t>(nodes_.first + 16 * node_++);
        return n >= 0 ? n : (good = false, 0);
    }
    void skip(std::size_t n) { buffer_ += n; }
    std::size_t variadic() {
        if (count_ >= counts_.size) return good = false, 0;
        const std::int64_t n = b_.read<std::int64_t>(counts_.first + 8 * count_++);
        return n >= 0 && std::uint64_t(n) <= buffers_.size ? std::size_t(n) : (good = false, 0);
    }
    // The next one, decompressed into *storage when it is not as it is. It may be empty.
    std::string_view buffer(std::string* storage) {
        if (buffer_ >= buffers_.size) return good = false, std::string_view();
        const std::size_t at = buffers_.first + 16 * buffer_++;
        const std::int64_t from = b_.read<std::int64_t>(at), length = b_.read<std::int64_t>(at + 8);
        if (from < 0 || length < 0 || std::uint64_t(from) > body_.size() || std::uint64_t(length) > body_.size() - std::uint64_t(from)) return good = false, std::string_view();
        std::string_view bytes = body_.substr(std::size_t(from), std::size_t(length));
        if (!compressed_ || bytes.empty()) return bytes;
        const std::int64_t whole = FlatBuffer(bytes).read<std::int64_t>(0);
        if (bytes.size() < 8) return good = false, std::string_view();
        bytes.remove_prefix(8);
        if (whole == -1) return bytes;  // (it would not have got shorter)
        if (whole < 0 || whole > kLargestBuffer || std::uint64_t(whole) > (std::uint64_t(1) << 20) + 40000 * std::uint64_t(bytes.size())) return good = false, std::string_view();
        auto out = decompressed(codec_, bytes, std::size_t(whole));
        if (!out) return good = false, std::string_view();
        *storage = std::move(*out);
        return *storage;
    }

private:
    const FlatBuffer& b_;
    std::string_view body_;
    FlatBuffer::Vector nodes_, buffers_, counts_;
    std::size_t node_ = 0, buffer_ = 0, count_ = 0;
    Codec codec_ = Codec::None;
    bool compressed_ = false;
};

bool bitOf(std::string_view bits, std::size_t i) { return static_cast<unsigned char>(bits[i / 8]) >> (i % 8) & 1; }

std::int64_t integerAt(const char* p, unsigned width, bool isSigned) {
    std::uint64_t v = 0;
    for (unsigned i = 0; i < width; ++i) v |= std::uint64_t(static_cast<unsigned char>(p[i])) << (8 * i);
    if (isSigned && width < 8 && v >> (8 * width - 1)) v |= ~std::uint64_t(0) << (8 * width);
    return std::int64_t(v);
}

// The buffers of the values of a column in a batch
struct Cells {
    std::string held[3];
    std::string_view valid, values, texts;
    std::vector<std::string> heldMore;
    std::vector<std::string_view> more;  // of a view: the buffers that its longer texts are in
};

// Whether the buffers have as many values as they should
bool whole(const Layout& l, const Cells& c, std::size_t rows) {
    if (!c.valid.empty() && c.valid.size() < (rows + 7) / 8) return false;
    switch (l.how) {
    case Layout::Nothing: return true;
    case Layout::Bits: return c.values.size() >= (rows + 7) / 8;
    case Layout::Texts: return rows == 0 || (rows < std::numeric_limits<std::size_t>::max() / 16 && c.values.size() >= (rows + 1) * l.width);
    default: return rows <= c.values.size() / l.width;
    }
}

// The value of a row, or nothing with *good false when it is not in the buffers
template <class F>
bool give(const Layout& l, const Cells& c, std::size_t row, const F& to) {
    const char* p = l.how == Layout::Bits || l.how == Layout::Nothing ? nullptr : c.values.data() + row * l.width;
    switch (l.how) {
    case Layout::Nothing: return false;
    case Layout::Bits: return to(std::int64_t(bitOf(c.values, row))), true;
    case Layout::Texts: {
        const std::int64_t from = integerAt(p, l.width, true), end = integerAt(p + l.width, l.width, true);
        if (from < 0 || end < from || std::uint64_t(end) > c.texts.size()) return false;
        return to(c.texts.substr(std::size_t(from), std::size_t(end - from))), true;
    }
    case Layout::Views: {
        const std::int64_t length = integerAt(p, 4, true);
        if (length < 0) return false;
        if (length <= 12) return to(std::string_view(p + 4, std::size_t(length))), true;
        const std::int64_t buffer = integerAt(p + 8, 4, true), from = integerAt(p + 12, 4, true);
        if (buffer < 0 || std::uint64_t(buffer) >= c.more.size() || from < 0 || std::uint64_t(from) > c.more[std::size_t(buffer)].size() || std::uint64_t(length) > c.more[std::size_t(buffer)].size() - std::uint64_t(from)) return false;
        return to(c.more[std::size_t(buffer)].substr(std::size_t(from), std::size_t(length))), true;
    }
    case Layout::Numbers: break;
    }
    if (l.isBytes) {
        const std::string_view bytes(p, l.width);
        if (!l.reversed) return to(bytes), true;
        return to(std::string_view(std::string(bytes.rbegin(), bytes.rend()))), true;
    }
    if (!l.isReal) return to(integerAt(p, l.width, l.isSigned)), true;
    const std::uint64_t bits = std::uint64_t(integerAt(p, l.width, false));
    double v = 0;
    if (l.width == 8) std::memcpy(&v, &bits, 8);
    else {
        const std::uint32_t half = std::uint32_t(bits);
        float single;
        std::memcpy(&single, &half, 4);
        v = single;
    }
    return to(v), true;
}

// A column of the table: a field of the schema, perhaps within structures, or one of the values of a list of a fixed size
struct Leaf {
    const Field* field;       // that has the values
    const Field* top;         // that says what they are about
    std::string name;
    std::size_t part = 0, parts = 1;
    bool readable = true;
    std::string form;
};

struct File {
    std::string_view bytes;
    std::vector<Field> fields;
    std::vector<Parameter> parameters;
    std::vector<Message> dictionaries, batches;
    int version = 4;
};

void gather(const Field& f, const std::string& name, std::vector<Leaf>* out) {
    const bool plain = f.layout.values.kind != Kind::Unreadable;
    if (f.type == Struct && !f.dictionary && !f.children.empty()) {
        for (const Field& child : f.children) gather(child, name + "." + child.name, out);
        return;
    }
    if (f.type == FixedSizeList && !f.dictionary && f.size > 0 && f.size <= kMostParts && !f.children[0].dictionary && f.children[0].layout.values.kind != Kind::Unreadable) {
        for (std::int64_t i = 0; i < f.size; ++i) out->push_back({&f.children[0], &f, name + "[" + std::to_string(i) + "]", std::size_t(i), std::size_t(f.size), true, ""});
        return;
    }
    out->push_back({&f, &f, name, 0, 1, plain, f.form});
}

bool open(std::string_view bytes, File* out, std::string* why) {
    out->bytes = bytes;
    const auto fail = [&](const char* text) { return *why = std::string("this Feather or Arrow file is ") + text, false; };
    if (bytes.size() < 8 + 4 + 6 || bytes.substr(bytes.size() - 6) != "ARROW1") return fail("cut short: it has no end");
    const std::uint32_t length = FlatBuffer(bytes).read<std::uint32_t>(bytes.size() - 10);
    if (length > bytes.size() - 18) return fail("damaged: its description is not whole");
    const FlatBuffer b(bytes.substr(bytes.size() - 10 - length, length));
    const std::size_t footer = b.root(), schema = b.table(footer, 1);
    if (schema == 0 || !b.good()) return fail("damaged: its description cannot be read");
    if (b.number<std::int16_t>(schema, 0) != 0) return fail("written with the highest byte first, which is not read");
    const FlatBuffer::Vector fields = b.vector(schema, 1, 4), notes = b.vector(schema, 2, 4);
    std::size_t count = 0;
    bool good = true;
    for (std::size_t i = 0; i < fields.size && good && b.good(); ++i) out->fields.push_back(readField(b, b.tableOf(fields, i), 0, &count, &good));
    for (std::size_t i = 0; i < notes.size && b.good(); ++i) {
        const std::size_t pair = b.tableOf(notes, i);
        const std::string_view key = b.text(pair, 0);
        if (key != "pandas") out->parameters.push_back({textOf(key), textOf(b.text(pair, 1)), "", ""});
    }
    out->version = b.number<std::int16_t>(footer, 0);
    for (const int which : {2, 3}) {
        const FlatBuffer::Vector blocks = b.vector(footer, which, 24);
        for (std::size_t i = 0; i < blocks.size && b.good(); ++i) {
            const std::size_t at = blocks.first + 24 * i;
            Message m;
            const std::int64_t from = b.read<std::int64_t>(at), body = b.read<std::int64_t>(at + 16);
            const std::int32_t head = b.read<std::int32_t>(at + 8);
            if (from < 0 || body < 0 || head < 0 || !readMessage(bytes, std::uint64_t(from), std::uint64_t(head), std::uint64_t(body), &m)) return fail("damaged, or cut short: its parts are not in it");
            (which == 2 ? out->dictionaries : out->batches).push_back(m);
        }
    }
    if (!good || !b.good()) return fail("damaged: its description cannot be read");
    return !out->fields.empty() || fail("empty: it has no columns");
}

// Reads the batches into the columns that are wanted
class Reading {
public:
    Reading(const File& file, const std::vector<Leaf>& leaves, std::vector<std::optional<ColumnBuilder>>* columns) : file_(file) {
        for (std::size_t c = 0; c < leaves.size(); ++c)
            if ((*columns)[c]) wanted_[leaves[c].field].push_back({leaves[c].part, leaves[c].parts, &*(*columns)[c]});
        for (const Field& f : file.fields) findDictionaries(f);
    }

    bool readDictionaries() {
        for (const Message& m : file_.dictionaries) {
            const FlatBuffer b(m.head);
            const std::size_t message = b.root(), one = b.number<std::uint8_t>(message, 1) == 2 ? b.table(message, 2) : 0, batch = b.table(one, 1);
            const std::int64_t id = b.number<std::int64_t>(one, 0);
            if (batch == 0 || !b.good()) return false;
            const auto found = valuesOf_.find(id);
            if (found == valuesOf_.end()) continue;  // (of no column that is wanted)
            if (b.number<std::uint8_t>(one, 2) == 0 || !dictionaries_.count(id)) dictionaries_.insert_or_assign(id, ColumnBuilder(found->second->layout.values));
            Batch data(b, batch, m.body);
            const std::int64_t n = data.node();
            Cells c;
            if (found->second->layout.how == Layout::Nothing || !take(&data, found->second->layout, &c) || !data.good || std::uint64_t(n) > kMostCells || !whole(found->second->layout, c, std::size_t(n))) return false;
            ColumnBuilder& to = dictionaries_.at(id);
            for (std::size_t i = 0; i < std::size_t(n); ++i) add(found->second->layout, c, i, &to);
            if (!good_) return false;
        }
        return true;
    }

    // At most `most` rows of it
    bool readBatch(const Message& m, std::size_t most, std::size_t* rows) {
        const FlatBuffer b(m.head);
        const std::size_t message = b.root(), batch = b.number<std::uint8_t>(message, 1) == 3 ? b.table(message, 2) : 0;
        if (batch == 0) return false;
        Batch data(b, batch, m.body);
        *rows = std::size_t(std::min<std::uint64_t>(std::uint64_t(data.rows), most));
        for (const Field& f : file_.fields) {
            if (!field(f, &data, *rows, {}) || !data.good || !b.good()) return false;
        }
        return good_;
    }

private:
    struct To {
        std::size_t part, parts;
        ColumnBuilder* column;
    };

    void findDictionaries(const Field& f) {
        if (f.dictionary && wanted_.count(&f)) valuesOf_.emplace(*f.dictionary, &f);
        for (const Field& child : f.children) findDictionaries(child);
    }

    bool take(Batch* data, const Layout& l, Cells* c) {
        if (l.how == Layout::Nothing) return true;
        c->valid = data->buffer(&c->held[0]), c->values = data->buffer(&c->held[1]);
        if (l.how == Layout::Texts) c->texts = data->buffer(&c->held[2]);
        if (l.how == Layout::Views) {
            const std::size_t n = data->variadic();
            c->heldMore.resize(n);
            for (std::size_t i = 0; i < n && data->good; ++i) c->more.push_back(data->buffer(&c->heldMore[i]));
        }
        return data->good;
    }

    void add(const Layout& l, const Cells& c, std::size_t row, ColumnBuilder* to) {
        if ((!c.valid.empty() && !bitOf(c.valid, row)) || l.how == Layout::Nothing) return to->addMissing();
        if (!give(l, c, row, [&](const auto& v) { to->add(v); })) good_ = false;
    }

    // The next field of the batch and those within it. `above`: which rows are there in what it is within; empty when all are.
    bool field(const Field& f, Batch* data, std::size_t rows, const std::vector<bool>& above) {
        const std::int64_t length = data->node();
        if (!data->good) return false;
        const auto to = wanted_.find(&f);
        const Layout& l = f.dictionary ? f.places : f.layout;
        if (f.dictionary || (f.type != Struct && f.type != FixedSizeList && f.children.empty() && f.type != Union && f.type != RunEndEncoded)) {
            if (to == wanted_.end()) return skipBuffers(f, l, data);
            Cells c;
            if (!take(data, l, &c)) return false;
            const std::vector<To>& all = to->second;
            const std::size_t parts = all[0].parts;
            if (std::uint64_t(length) < std::uint64_t(rows) * parts || !whole(l, c, rows * parts)) return false;
            const ColumnBuilder* dictionary = nullptr;
            if (f.dictionary) {
                const auto found = dictionaries_.find(*f.dictionary);
                if (found == dictionaries_.end()) return false;
                dictionary = &found->second;
                if (dictionary->holdsBytes()) return bytesInDictionary(all, rows);
            }
            for (const To& one : all)
                for (std::size_t row = 0; row < rows && good_; ++row) {
                    const std::size_t i = row * parts + one.part;
                    if (!above.empty() && !above[row]) one.column->addMissing();
                    else if (!dictionary) add(l, c, i, one.column);
                    else if (!c.valid.empty() && !bitOf(c.valid, i)) one.column->addMissing();
                    else {
                        const std::int64_t place = integerAt(c.values.data() + i * l.width, l.width, l.isSigned);
                        if (place < 0 || std::uint64_t(place) >= dictionary->column.size()) return false;
                        one.column->addFrom(dictionary->column, std::size_t(place));
                    }
                }
            return good_;
        }
        if (f.type == Struct || f.type == FixedSizeList) {
            std::string storage;
            const std::string_view valid = data->buffer(&storage);
            if (!data->good || (!valid.empty() && valid.size() < (std::uint64_t(rows) + 7) / 8) || std::uint64_t(length) < rows) return false;
            std::vector<bool> here = above;
            if (!valid.empty()) {
                here.resize(rows, true);
                for (std::size_t i = 0; i < rows; ++i) here[i] = here[i] && bitOf(valid, i);
            }
            for (const Field& child : f.children)
                if (!field(child, data, f.type == Struct || wanted_.count(&child) ? rows : 0, here)) return false;
            return true;
        }
        if (!skipBuffers(f, l, data)) return false;
        for (const Field& child : f.children)
            if (!field(child, data, 0, {})) return false;
        return true;
    }

    bool bytesInDictionary(const std::vector<To>& all, std::size_t rows) {
        for (const To& one : all)
            for (std::size_t row = 0; row < rows; ++row) one.column->add(std::string_view("\xFF", 1));
        return true;
    }

    bool skipBuffers(const Field& f, const Layout& l, Batch* data) {
        if (f.dictionary) return data->skip(2), true;
        switch (f.type) {
        case Null: case RunEndEncoded: return true;
        case Union: data->skip((f.sparse ? 1 : 2) + (file_.version < 4 ? 1 : 0)); return true;
        case List: case LargeList: case Map: data->skip(2); return true;
        case ListView: case LargeListView: data->skip(3); return true;
        case Interval: data->skip(2); return true;
        default: break;
        }
        data->skip(l.how == Layout::Texts ? 3 : 2);
        if (l.how == Layout::Views) data->skip(data->variadic());
        return data->good;
    }

    const File& file_;
    std::map<const Field*, std::vector<To>> wanted_;
    std::map<std::int64_t, const Field*> valuesOf_;
    std::map<std::int64_t, ColumnBuilder> dictionaries_;
    bool good_ = true;
};

// The columns that are wanted of the leaves, and after they are read the table that they make
struct Columns {
    Columns(const std::vector<Leaf>& all, const ReadOptions& o) : leaves(all), options(o) {
        std::vector<std::string_view> given;
        for (const Leaf& leaf : leaves) given.push_back(leaf.name);
        names = columnNames(given, given.size());
        for (std::size_t c = 0; c < leaves.size(); ++c) {
            if (leaves[c].readable && !skips(c)) builders.emplace_back(ColumnBuilder(leaves[c].field->layout.values)), ++wanted;
            else builders.emplace_back();
        }
    }
    const std::vector<Leaf>& leaves;
    const ReadOptions& options;
    std::vector<std::string> names;
    std::vector<std::optional<ColumnBuilder>> builders;
    std::uint64_t wanted = 0;

    bool skips(std::size_t c) const { return c < options.columns.size() && options.columns[c].skip; }

    Table table(std::uint64_t rows, std::vector<ImportNote>* notes) {
        Table out;
        std::string none;
        for (std::size_t c = 0; c < leaves.size(); ++c) {
            if (skips(c)) continue;
            if (!builders[c] || builders[c]->holdsBytes()) {
                ImportNote note;
                note.kind = ImportNote::Kind::LeftOut, note.column = names[c], note.count = std::size_t(rows), note.example = exampleOf(leaves[c].form);
                notes->push_back(std::move(note));
                continue;
            }
            ColumnBuilder& b = *builders[c];
            if (c < options.columns.size() && options.columns[c].type) chooseType(&b.column, *options.columns[c].type, [](std::size_t row) { return row + 1; }, &b.note);
            b.note.column = names[c];
            if (b.note.count > 0) notes->push_back(std::move(b.note));
            if (const Field& top = *leaves[c].top; !top.unit.empty()) b.column.unit = top.unit;
            b.column.description = leaves[c].top->description;
            out.addColumn(names[c], std::move(b.column), &none);
        }
        return out;
    }
};

std::uint64_t mostRows(std::size_t bytes, std::uint64_t columns) { return std::min<std::uint64_t>(kMostCells, kCellsOfAnyFile + 256 * std::uint64_t(bytes)) / std::max<std::uint64_t>(columns, 1); }

std::optional<Table> tableOf(const File& file, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::uint64_t* rows, std::string* error) {
    const char* const kDamaged = "this Feather or Arrow file is damaged: its rows cannot be read";
    std::vector<Leaf> leaves;
    for (const Field& f : file.fields) gather(f, f.name, &leaves);
    Columns columns(leaves, options);
    *rows = 0;
    for (const Message& m : file.batches) {
        const FlatBuffer b(m.head);
        const std::int64_t n = b.number<std::int64_t>(b.table(b.root(), 2), 0);
        if (n < 0 || !b.good()) return *error = kDamaged, std::nullopt;
        if (std::uint64_t(n) > mostRows(file.bytes.size(), columns.wanted) - *rows) return *error = "the table is too large", std::nullopt;
        *rows += std::uint64_t(n);
    }
    Reading reading(file, leaves, &columns.builders);
    if (!reading.readDictionaries()) return *error = "this Feather or Arrow file is damaged: a dictionary cannot be read", std::nullopt;
    std::uint64_t done = 0;
    for (const Message& m : file.batches) {
        if (done >= most) break;
        std::size_t here = 0;
        if (!reading.readBatch(m, std::size_t(most - done), &here)) return *error = kDamaged, std::nullopt;
        done += here;
        if (options.progress && !options.progress(*rows ? double(done) / double(*rows) : 1)) return *error = "", std::nullopt;
    }
    Table out = columns.table(*rows, notes);
    out.parameters = file.parameters;
    return out;
}

// The first version of Feather: the buffers of each column one after another, and at the end what they are
std::optional<Table> tableOfFirst(std::string_view bytes, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::uint64_t* rows, std::string* error) {
    const auto damaged = [&](const char* what) { return *error = std::string("this Feather file is damaged, or cut short: ") + what, std::nullopt; };
    if (bytes.size() < 16 || bytes.substr(bytes.size() - 4) != "FEA1") return damaged("it has no end");
    const std::uint32_t length = FlatBuffer(bytes).read<std::uint32_t>(bytes.size() - 8);
    if (length > bytes.size() - 12) return damaged("its description is not whole");
    const FlatBuffer b(bytes.substr(bytes.size() - 8 - length, length));
    const std::size_t root = b.root();
    const std::int64_t count = b.number<std::int64_t>(root, 1);
    const FlatBuffer::Vector all = b.vector(root, 2, 4);
    if (!b.good() || count < 0 || all.size > kMostFields) return damaged("its description cannot be read");
    // An array: its layout by its type, and its place in the file
    struct Array {
        Layout layout;
        std::int64_t offset = 0, length = 0, missing = 0, size = 0;
    };
    const auto array = [&](std::size_t at) {
        Array a;
        Layout& l = a.layout;
        const int type = b.number<std::int8_t>(at, 0);
        const auto set = [&](Layout::How how, unsigned width, Kind kind) { l.how = how, l.width = width, l.values.kind = kind; };
        if (type == 0) set(Layout::Bits, 0, Kind::Boolean);
        else if (type >= 1 && type <= 8) set(Layout::Numbers, 1u << (type - 1) % 4, type <= 4 ? Kind::Integer : Kind::Unsigned), l.isSigned = type <= 4;
        else if (type == 9 || type == 10) set(Layout::Numbers, type == 9 ? 4 : 8, Kind::Real), l.isReal = true;
        else if (type == 11 || type == 12) set(Layout::Texts, 4, type == 11 ? Kind::Text : Kind::Bytes);
        else if (type == 17 || type == 18) set(Layout::Texts, 8, type == 17 ? Kind::Text : Kind::Bytes);
        a.offset = b.number<std::int64_t>(at, 2), a.length = b.number<std::int64_t>(at, 3), a.missing = b.number<std::int64_t>(at, 4), a.size = b.number<std::int64_t>(at, 5);
        return a;
    };
    const auto cells = [&](const Array& a, Cells* c) {
        if (a.offset < 0 || a.size < 0 || std::uint64_t(a.offset) > bytes.size() || std::uint64_t(a.size) > bytes.size() - std::uint64_t(a.offset) || a.length < 0 || std::uint64_t(a.length) > bytes.size() * 8) return false;
        std::string_view left = bytes.substr(std::size_t(a.offset), std::size_t(a.size));
        const auto next = [&](std::uint64_t size) {  // (each begins at a multiple of 8)
            const std::string_view one = left.substr(0, std::size_t(std::min<std::uint64_t>(size, left.size())));
            left.remove_prefix(std::size_t(std::min<std::uint64_t>((size + 7) / 8 * 8, left.size())));
            return one;
        };
        const std::uint64_t n = std::uint64_t(a.length);
        if (a.missing > 0 && (c->valid = next((n + 7) / 8)).empty() && n > 0) return false;
        if (a.layout.how == Layout::Texts) c->values = next((n + 1) * a.layout.width), c->texts = left;
        else c->values = left;
        return whole(a.layout, *c, std::size_t(n));
    };
    std::vector<Field> fields(all.size);
    std::vector<Array> values(all.size), levels(all.size);
    std::vector<Leaf> leaves;
    for (std::size_t i = 0; i < all.size; ++i) {
        const std::size_t column = b.tableOf(all, i), more = b.table(column, 3);
        const int kind = b.number<std::uint8_t>(column, 2);
        Field& f = fields[i];
        f.name = textOf(b.text(column, 0));
        values[i] = array(b.table(column, 1));
        if (kind == 1) levels[i] = array(b.table(more, 0)), f.dictionary = 0, f.places = values[i].layout;
        else if (kind == 2 || kind == 4) values[i].layout.values.kind = kind == 2 ? Kind::Timestamp : Kind::Duration, values[i].layout.values.unit = kUnits[std::clamp<int>(b.number<std::int8_t>(more, 0), 0, 3)];
        else if (kind == 3) values[i].layout.values.kind = Kind::Date;
        f.layout = kind == 1 ? levels[i].layout : values[i].layout;
        if (kind >= 1 && values[i].layout.how != Layout::Numbers) return damaged("a column has a type that is none");
        if (!b.good() || values[i].length != count) return damaged("its description cannot be read");
        leaves.push_back({&f, &f, f.name, 0, 1, f.layout.values.kind != Kind::Unreadable, "type " + std::to_string(b.number<std::int8_t>(b.table(column, 1), 0))});
    }
    *rows = std::uint64_t(count);
    Columns columns(leaves, options);
    if (*rows > mostRows(bytes.size(), columns.wanted)) return *error = "the table is too large", std::nullopt;
    const std::size_t here = std::size_t(std::min<std::uint64_t>(*rows, most));
    std::uint64_t done = 0;
    for (std::size_t i = 0; i < fields.size(); ++i) {
        if (!columns.builders[i]) continue;
        ColumnBuilder& to = *columns.builders[i];
        Cells c, d;
        if (!cells(values[i], &c)) return damaged("the values of a column are not in it");
        bool good = true;
        ColumnBuilder dictionary(fields[i].layout.values);
        const auto add = [&](const Layout& l, const Cells& from, std::size_t row, ColumnBuilder* out) {
            if (!from.valid.empty() && !bitOf(from.valid, row)) return out->addMissing();
            good = give(l, from, row, [&](const auto& v) { out->add(v); }) && good;
        };
        if (fields[i].dictionary) {
            if (!cells(levels[i], &d)) return damaged("the values of a column are not in it");
            for (std::size_t k = 0; k < std::size_t(levels[i].length) && good; ++k) add(levels[i].layout, d, k, &dictionary);
        }
        for (std::size_t row = 0; row < here && good; ++row) {
            if (!fields[i].dictionary) add(values[i].layout, c, row, &to);
            else if (!c.valid.empty() && !bitOf(c.valid, row)) to.addMissing();
            else {
                const std::int64_t place = integerAt(c.values.data() + row * values[i].layout.width, values[i].layout.width, values[i].layout.isSigned);
                good = place >= 0 && std::uint64_t(place) < dictionary.column.size();
                if (good) to.addFrom(dictionary.column, std::size_t(place));
            }
        }
        if (!good) return damaged("the values of a column are not in it");
        ++done;
        if (options.progress && !options.progress(double(done) / double(columns.wanted))) return *error = "", std::nullopt;
    }
    Table out = columns.table(*rows, notes);
    if (const std::string_view text = b.text(root, 0); !text.empty()) out.parameters.push_back({"DESCRIPTION", textOf(text), "", ""});
    return out;
}

std::optional<Table> tableOf(std::string_view bytes, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::uint64_t* rows, std::string* error) {
    if (bytes.substr(0, 4) == "FEA1") return tableOfFirst(bytes, most, options, notes, rows, error);
    File file;
    if (!open(bytes, &file, error)) return std::nullopt;
    return tableOf(file, most, options, notes, rows, error);
}

}  // namespace

std::optional<std::vector<TableInFile>> tablesInArrow(std::string_view bytes, std::size_t sampleRows, std::string* error) {
    std::vector<ImportNote> none;
    std::uint64_t rows = 0;
    auto sample = tableOf(bytes, sampleRows, ReadOptions(), &none, &rows, error);
    if (!sample) return std::nullopt;
    TableInFile one;
    one.header = true;
    one.sample = std::move(*sample);
    one.more = rows > sampleRows;
    std::vector<TableInFile> out;
    out.push_back(std::move(one));
    return out;
}

std::optional<Table> readArrow(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    std::uint64_t rows = 0;
    auto out = tableOf(bytes, which > 0 ? 0 : std::numeric_limits<std::size_t>::max(), options, notes, &rows, error);
    if (out && which > 0) return *error = "the file has no such table", std::nullopt;
    return out;
}

void describeByArrow(std::string_view schema, Table* table) {
    const auto bytes = support::decodeBase64(schema);
    Message m;
    if (!bytes || !readMessage(*bytes, 0, bytes->size(), 0, &m)) return;
    const FlatBuffer b(m.head);
    const std::size_t message = b.root(), of = b.number<std::uint8_t>(message, 1) == 1 ? b.table(message, 2) : 0;
    const FlatBuffer::Vector fields = b.vector(of, 1, 4);
    for (std::size_t i = 0; i < fields.size && b.good(); ++i) {
        const std::size_t field = b.tableOf(fields, i);
        Field f;
        f.name = textOf(b.text(field, 0));
        readNotes(b, b.vector(field, 6, 4), &f);
        const Column* c = table->column(f.name);
        if (c && (!f.unit.empty() || !f.description.empty())) table->describeColumn(f.name, f.unit.empty() ? c->unit : f.unit, f.description);
    }
}

}  // namespace calculate_plot::tables
