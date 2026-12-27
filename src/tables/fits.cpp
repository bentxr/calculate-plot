// FITS files (the FITS standard 4.0): their binary and ASCII tables. Images are passed over.
#include "tables/file_tables.hpp"
#include "tables/text_file.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <limits>
#include <map>

namespace calculate_plot::tables {

namespace {

constexpr std::size_t kBlock = 2880, kCard = 80;
constexpr std::int64_t kMostParts = 256;  // elements of a cell that become columns of their own
constexpr std::uint64_t kMostCells = std::uint64_t(1) << 28;
constexpr std::size_t kProgressRows = 65536;
constexpr double kTwo63 = 9223372036854775808.0;

struct Card {
    std::string name, value, comment;
    bool isText = false;  // written between quotes
};

std::string_view withoutEnd(std::string_view s) {
    const std::size_t last = s.find_last_not_of(' ');
    return s.substr(0, last == std::string_view::npos ? 0 : last + 1);
}
std::string_view withoutSpaces(std::string_view s) {
    s = withoutEnd(s);
    return s.substr(std::min(s.find_first_not_of(' '), s.size()));
}

// "'it''s'  / comment", "2016.0 / comment"
void readValue(std::string_view field, Card* out) {
    field = withoutSpaces(field);
    std::size_t end = 0;
    if (!field.empty() && field[0] == '\'') {
        out->isText = true;
        std::string text;
        for (end = 1; end < field.size(); ++end) {
            if (field[end] == '\'' && (end + 1 == field.size() || field[end + 1] != '\'')) break;
            if (field[end] == '\'') ++end;
            text += field[end];
        }
        out->value = textOf(withoutEnd(text));
        end = std::min(field.size(), end + 1);
    } else {
        end = std::min(field.find('/'), field.size());
        out->value = textOf(withoutSpaces(field.substr(0, end)));
        if (out->value == "T") out->value = "True";
        if (out->value == "F") out->value = "False";
    }
    const std::size_t slash = field.find('/', end);
    if (slash != std::string_view::npos) out->comment = textOf(withoutSpaces(field.substr(slash + 1)));
}

struct Header {
    std::vector<Card> cards;

    const Card* find(const std::string& name) const {
        for (const Card& c : cards)
            if (c.name == name) return &c;
        return nullptr;
    }
    std::string text(const std::string& name) const {
        const Card* c = find(name);
        return c ? c->value : std::string();
    }
    std::int64_t integer(const std::string& name, std::int64_t otherwise) const {
        const Card* c = find(name);
        std::int64_t value = 0;
        return c && readInteger(c->value, &value) ? value : otherwise;
    }
    double real(const std::string& name, double otherwise) const {
        const Card* c = find(name);
        if (!c) return otherwise;
        std::string s = c->value;
        std::replace(s.begin(), s.end(), 'D', 'E');
        double value = 0;
        return readReal(s, '.', &value) ? value : otherwise;
    }
};

// The header at *at, which is then after its last block. False when it has no end.
bool readHeader(std::string_view bytes, std::size_t* at, Header* out) {
    bool continues = false;  // the last text ends in &
    for (std::size_t i = *at; i + kCard <= bytes.size(); i += kCard) {
        const std::string_view card = bytes.substr(i, kCard), name = withoutEnd(card.substr(0, 8));
        if (name == "END") return *at = std::min(bytes.size(), *at + ((i + kCard - *at) + kBlock - 1) / kBlock * kBlock), true;
        if (name == "CONTINUE" && continues) {
            Card more;
            readValue(card.substr(8), &more);
            Card& of = out->cards.back();
            of.value.pop_back();
            of.value += more.value;
            if (!more.comment.empty()) of.comment += (of.comment.empty() ? "" : " ") + more.comment;
            continues = !of.value.empty() && of.value.back() == '&';
            continue;
        }
        continues = false;
        Card c;
        c.name = textOf(name);
        if (card.substr(8, 2) == "= ") {
            readValue(card.substr(10), &c);
            continues = c.isText && !c.value.empty() && c.value.back() == '&';
        } else if (name == "HIERARCH" && card.find('=') != std::string_view::npos) {
            c.name = textOf(withoutSpaces(card.substr(8, card.find('=') - 8)));
            readValue(card.substr(card.find('=') + 1), &c);
        } else {
            c.value = textOf(withoutEnd(card.substr(8)));
        }
        out->cards.push_back(std::move(c));
    }
    return false;
}

// Whether a card says how the table is written and not what it is about
bool isStructural(const std::string& name) {
    static const std::array<const char*, 15> whole = {"", "XTENSION", "SIMPLE", "BITPIX", "NAXIS", "PCOUNT", "GCOUNT", "TFIELDS", "EXTNAME", "EXTEND", "THEAP", "CHECKSUM", "DATASUM", "LONGSTRN", "CONTINUE"};
    static const std::array<const char*, 9> numbered = {"NAXIS", "TTYPE", "TFORM", "TUNIT", "TNULL", "TSCAL", "TZERO", "TDISP", "TBCOL"};
    if (std::find(whole.begin(), whole.end(), name) != whole.end()) return true;
    const std::string stem = name.substr(0, name.find_last_not_of("0123456789") + 1);
    return stem != name && (stem == "TDIM" || std::find(numbered.begin(), numbered.end(), stem) != numbered.end());
}

struct Field {
    std::string name, unit, description, form;
    char type = 0;
    std::int64_t repeat = 1;     // elements in a cell; the characters of a text
    std::size_t at = 0;          // in the row
    std::size_t width = 0;       // of an element, or of an ASCII table's field
    std::optional<std::int64_t> null;
    std::string nullText;        // of an ASCII table
    double scale = 1, zero = 0;
    bool readable = true;

    std::size_t parts() const { return type == 'A' || !readable ? 1 : std::size_t(repeat); }
};

struct FitsTable {
    Header header;
    std::string_view data;
    std::vector<Field> fields;
    std::size_t rows = 0, rowBytes = 0;
    std::size_t number = 0;  // of its extension, from 1
    bool ascii = false;
};

// Bytes of an element by its letter; 0 for what is none
std::size_t widthOf(char type) {
    switch (type) {
    case 'L': case 'B': case 'A': return 1;
    case 'I': return 2;
    case 'J': case 'E': return 4;
    case 'K': case 'D': case 'C': case 'P': return 8;
    case 'M': case 'Q': return 16;
    default: return 0;
    }
}

bool readFields(FitsTable* t, std::string* why) {
    const Header& h = t->header;
    const std::int64_t count = h.integer("TFIELDS", -1), rows = h.integer("NAXIS2", -1), rowBytes = h.integer("NAXIS1", -1);
    if (count < 0 || count > 999 || rows < 0 || rowBytes < 0) return *why = "a table's header is not complete", false;
    t->rows = std::size_t(rows), t->rowBytes = std::size_t(rowBytes);
    std::size_t at = 0;
    for (std::int64_t i = 1; i <= count; ++i) {
        const std::string n = std::to_string(i);
        Field f;
        f.name = h.text("TTYPE" + n), f.unit = h.text("TUNIT" + n), f.form = h.text("TFORM" + n);
        if (const Card* c = h.find("TTYPE" + n)) f.description = c->comment;
        f.scale = h.real("TSCAL" + n, 1), f.zero = h.real("TZERO" + n, 0);
        const std::string wrong = "column " + n + " of a table has no format that is one: '" + f.form + "'";
        std::size_t digits = 0;
        std::int64_t number = 1;
        if (t->ascii) {
            f.type = f.form.empty() ? 0 : f.form[0];
            const std::string rest = f.form.substr(std::min<std::size_t>(1, f.form.size()));
            const std::int64_t from = h.integer("TBCOL" + n, 0);
            if (!std::strchr("AIFED", f.type) || !f.type || !readInteger(rest.substr(0, rest.find('.')), &number) || number < 1 || from < 1 || from - 1 > rowBytes - number) return *why = wrong, false;
            f.at = std::size_t(from - 1), f.width = std::size_t(number);
            f.nullText = std::string(withoutSpaces(h.text("TNULL" + n)));
        } else {
            while (digits < f.form.size() && f.form[digits] >= '0' && f.form[digits] <= '9') ++digits;
            if (digits > 9 || (digits > 0 && !readInteger(f.form.substr(0, digits), &number)) || digits == f.form.size()) return *why = wrong, false;
            f.type = f.form[digits], f.repeat = number, f.width = widthOf(f.type), f.at = at;
            if (f.width == 0 && f.type != 'X') return *why = wrong, false;
            at += f.type == 'X' ? std::size_t(number + 7) / 8 : std::size_t(number) * f.width;
            if (at > t->rowBytes) return *why = "the columns of a table do not fit in its rows", false;
            f.readable = number > 0 && (f.type == 'A' || (number <= kMostParts && !std::strchr("CMPQ", f.type)));
            std::int64_t null = 0;
            if (const Card* c = h.find("TNULL" + n); c && readInteger(c->value, &null)) f.null = null;
        }
        t->fields.push_back(std::move(f));
    }
    return true;
}

// The tables of the file, with their data
bool open(std::string_view bytes, std::vector<FitsTable>* out, std::string* why) {
    std::size_t at = 0;
    std::size_t number = 0;
    for (bool first = true; at < bytes.size(); first = false) {
        FitsTable t;
        t.number = number++;
        // (what follows the last one and is none is left)
        if (!first && bytes.substr(at, 8) != "XTENSION") break;
        if (!readHeader(bytes, &at, &t.header)) return *why = "this file is cut short: a header has no end", false;
        const Header& h = t.header;
        const std::int64_t axes = h.integer("NAXIS", 0), bits = h.integer("BITPIX", 8);
        const bool groups = first && h.text("GROUPS") == "True";
        double size = axes > 0 ? 1 : 0;  // (as a real: a product of what a file says may be anything)
        for (std::int64_t i = 1; i <= std::min<std::int64_t>(axes, 999); ++i) {
            const std::int64_t n = h.integer("NAXIS" + std::to_string(i), 0);
            if (n < 0) return *why = "this file is damaged: an axis has a negative length", false;
            if (!(groups && i == 1)) size *= double(n);
        }
        size = (size + double(std::max<std::int64_t>(0, h.integer("PCOUNT", 0)))) * double(std::max<std::int64_t>(1, h.integer("GCOUNT", 1))) * std::fabs(double(bits)) / 8;
        const std::string kind = h.text("XTENSION");
        t.ascii = kind == "TABLE";
        const bool isTable = !first && (t.ascii || kind == "BINTABLE");
        if (size > double(bytes.size() - at)) {
            if (isTable || !out->empty()) return *why = "this file is cut short: the data of '" + h.text("EXTNAME") + "' are not whole", false;
            return *why = "this file is cut short", false;
        }
        const std::size_t length = std::size_t(size);
        if (isTable) {
            t.data = bytes.substr(at, length);
            if (!readFields(&t, why)) return *why = "this file is damaged: " + *why, false;
            if (double(t.rows) * double(t.rowBytes) > double(length)) return *why = "this file is damaged: a table has fewer rows than it says", false;
            out->push_back(std::move(t));
        }
        at = std::min(bytes.size(), at + (length + kBlock - 1) / kBlock * kBlock);
    }
    return !out->empty() || (*why = "this file has no tables, only images or headers", false);
}

std::uint64_t bigEndian(const char* p, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v = v << 8 | static_cast<unsigned char>(p[i]);
    return v;
}
std::int64_t signedInteger(const char* p, char type) {
    switch (type) {
    case 'B': return static_cast<unsigned char>(*p);
    case 'I': return static_cast<std::int16_t>(bigEndian(p, 2));
    case 'J': return static_cast<std::int32_t>(bigEndian(p, 4));
    default: return static_cast<std::int64_t>(bigEndian(p, 8));
    }
}

__extension__ using Wide = __int128;

using GoesOn = std::function<bool(std::size_t row)>;

// The text of an ASCII table's field, or of a cell of characters: up to the first NUL
std::string_view characters(const FitsTable& t, const Field& f, std::size_t row) {
    std::string_view s = t.data.substr(row * t.rowBytes + f.at, t.ascii ? f.width : std::size_t(f.repeat));
    return withoutEnd(s.substr(0, s.find('\0')));
}

// The element `part` of each of the first `rows` cells. False when it was stopped.
bool readColumn(const FitsTable& t, const Field& f, std::size_t part, std::size_t rows, const GoesOn& goesOn, Column* out, ImportNote* note) {
    const char* first = t.data.data() + f.at + (f.type == 'X' ? part / 8 : part * f.width);
    const auto add = [&](std::size_t row, std::string_view example) {
        if (note->count++ == 0) note->example = exampleOf(example);
        if (note->lines.size() < 10) note->lines.push_back(row + 1);
    };
    const bool isInteger = std::strchr("BIJK", f.type) != nullptr && !t.ascii, scaled = f.scale != 1 || f.zero != 0;
    // Whole numbers stay so when only a whole number is added to them (how those without a sign are written)
    const bool whole = (isInteger || (t.ascii && f.type == 'I')) && f.scale == 1 && f.zero == std::floor(f.zero) && (t.ascii ? std::fabs(f.zero) < kTwo63 : std::fabs(f.zero) <= kTwo63);
    if (f.type == 'A') {
        *out = Column(ColumnType::Text);
        for (std::size_t row = 0; row < rows; ++row) {
            if (!goesOn(row)) return false;
            const std::string_view s = characters(t, f, row);
            if (s.empty() || (t.ascii && !f.nullText.empty() && withoutSpaces(s) == f.nullText)) out->appendMissing();
            else out->appendText(textOf(s));
        }
        return true;
    }
    if (t.ascii) {
        *out = Column(whole ? ColumnType::Integer : ColumnType::Real);
        for (std::size_t row = 0; row < rows; ++row) {
            if (!goesOn(row)) return false;
            std::string s(withoutSpaces(characters(t, f, row)));
            if (s.empty() || (!f.nullText.empty() && s == f.nullText)) {
                out->appendMissing();
                continue;
            }
            std::int64_t integer = 0;
            double real = 0;
            const std::string written = s;
            std::replace(s.begin(), s.end(), 'D', 'E');
            if (whole && readInteger(s, &integer) && std::fabs(double(integer) + f.zero) < kTwo63) out->appendInteger(integer + std::int64_t(f.zero));
            else if (!whole && readReal(s, '.', &real)) out->appendReal(scaled ? real * f.scale + f.zero : real);
            else out->appendMissing(), note->kind = ImportNote::Kind::Unread, note->type = out->type(), add(row, written);
        }
        return true;
    }
    if (f.type == 'L' || f.type == 'X') {
        *out = Column(ColumnType::Boolean);
        for (std::size_t row = 0; row < rows; ++row) {
            if (!goesOn(row)) return false;
            const char c = first[row * t.rowBytes];
            if (f.type == 'X') out->appendBoolean(static_cast<unsigned char>(c) >> (7 - part % 8) & 1);
            else if (c == 'T' || c == 'F') out->appendBoolean(c == 'T');
            else out->appendMissing();
        }
        return true;
    }
    if (isInteger && whole) {
        // (each fits in 64 bits, but for some of 64 with something added)
        const auto sum = [&](std::int64_t raw, std::int64_t* v) {
            if (f.zero == kTwo63) return *v = std::int64_t(std::uint64_t(raw) ^ std::uint64_t(1) << 63), raw < 0;
            return !__builtin_add_overflow(raw, std::int64_t(f.zero), v);
        };
        bool fits = f.zero < kTwo63 || f.type == 'K';
        std::int64_t v = 0;
        for (std::size_t row = 0; row < rows && fits && f.type == 'K' && f.zero != 0; ++row) {
            const std::int64_t raw = signedInteger(first + row * t.rowBytes, f.type);
            fits = (f.null && raw == *f.null) || sum(raw, &v);
        }
        if (fits) {
            *out = Column(ColumnType::Integer);
            for (std::size_t row = 0; row < rows; ++row) {
                if (!goesOn(row)) return false;
                const std::int64_t raw = signedInteger(first + row * t.rowBytes, f.type);
                if (f.null && raw == *f.null) out->appendMissing();
                else sum(raw, &v), out->appendInteger(v);
            }
            return true;
        }
        note->kind = ImportNote::Kind::RoundedIntegers, note->type = ColumnType::Real;
    }
    *out = Column(ColumnType::Real);
    for (std::size_t row = 0; row < rows; ++row) {
        if (!goesOn(row)) return false;
        const char* p = first + row * t.rowBytes;
        double v = 0;
        if (f.type == 'E') {
            const std::uint32_t b = std::uint32_t(bigEndian(p, 4));
            float single;
            std::memcpy(&single, &b, 4);
            v = single;
        } else if (f.type == 'D') {
            const std::uint64_t b = bigEndian(p, 8);
            std::memcpy(&v, &b, 8);
        } else {
            const std::int64_t raw = signedInteger(p, f.type);
            if (f.null && raw == *f.null) {
                out->appendMissing();
                continue;
            }
            v = double(raw);
            if (note->kind == ImportNote::Kind::RoundedIntegers) {
                const Wide exact = Wide(raw) + Wide(f.zero);  // (rounded once: near 0 nothing is lost)
                if (exact > std::numeric_limits<std::int64_t>::max() || exact < std::numeric_limits<std::int64_t>::min())
                    add(row, exact > 0 ? std::to_string(std::uint64_t(exact)) : std::string());
                out->appendReal(double(exact));
                continue;
            }
        }
        out->appendReal(scaled ? v * f.scale + f.zero : v);
    }
    return true;
}

std::vector<Parameter> parametersOf(const Header& h) {
    std::vector<Parameter> out;
    for (const Card& c : h.cards) {
        if (isStructural(c.name) || (c.value.empty() && c.comment.empty())) continue;
        Parameter p{c.name, c.value, "", c.comment};
        // (a unit stands before the comment: "[yr] of the positions")
        if (const std::size_t end = c.comment.find(']'); !c.comment.empty() && c.comment[0] == '[' && end != std::string::npos) {
            p.unit = c.comment.substr(1, end - 1);
            p.description = std::string(withoutSpaces(std::string_view(c.comment).substr(end + 1)));
        }
        out.push_back(std::move(p));
    }
    return out;
}

std::optional<Table> tableOf(const FitsTable& t, std::size_t rows, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    // A column of the table for each element of a cell: flux, or mags[0], mags[1]...
    struct Part {
        const Field* field;
        std::size_t part;
    };
    std::vector<Part> parts;
    std::vector<std::string> given;
    for (const Field& f : t.fields)
        for (std::size_t part = 0; part < f.parts(); ++part) {
            parts.push_back({&f, part});
            given.push_back(f.parts() == 1 || f.name.empty() ? f.name : f.name + "[" + std::to_string(part) + "]");
        }
    const std::vector<std::string> names = columnNames({given.begin(), given.end()}, given.size());
    const ReadOptions::ColumnChoice asItIs;  // (for a column nobody chose anything for)
    const auto choice = [&](std::size_t c) -> const ReadOptions::ColumnChoice& { return c < options.columns.size() ? options.columns[c] : asItIs; };
    std::uint64_t wanted = 0, done = 0;
    for (std::size_t c = 0; c < parts.size(); ++c) wanted += !choice(c).skip && parts[c].field->readable;
    if (wanted * rows > kMostCells) return *error = "the table '" + t.header.text("EXTNAME") + "' is too large", std::nullopt;
    Table out;
    std::string none;
    for (std::size_t c = 0; c < parts.size(); ++c) {
        const Field& f = *parts[c].field;
        if (choice(c).skip) continue;
        ImportNote note;
        note.column = names[c];
        if (!f.readable) {
            note.kind = ImportNote::Kind::LeftOut, note.count = rows, note.example = exampleOf(f.form);
            notes->push_back(std::move(note));
            continue;
        }
        const GoesOn goesOn = [&](std::size_t row) {
            return !options.progress || (row + 1) % kProgressRows != 0 || options.progress((double(done) + double(row) / double(rows)) / double(wanted));
        };
        Column column(ColumnType::Real);
        if (!readColumn(t, f, parts[c].part, rows, goesOn, &column, &note)) return *error = "", std::nullopt;
        ++done;
        if (choice(c).type) chooseType(&column, *choice(c).type, [](std::size_t row) { return row + 1; }, &note);
        if (note.count > 0) notes->push_back(std::move(note));
        column.unit = f.unit, column.description = f.description;
        out.addColumn(names[c], std::move(column), &none);
    }
    out.name = t.header.text("EXTNAME");
    out.parameters = parametersOf(t.header);
    return out;
}

}  // namespace

std::optional<std::vector<TableInFile>> tablesInFits(std::string_view bytes, std::size_t sampleRows, std::string* error) {
    std::vector<FitsTable> tables;
    if (!open(bytes, &tables, error)) return std::nullopt;
    std::vector<TableInFile> out;
    std::vector<ImportNote> none;
    for (const FitsTable& t : tables) {
        TableInFile one;
        auto sample = tableOf(t, std::min(t.rows, sampleRows), ReadOptions(), &none, error);
        if (!sample) return std::nullopt;
        one.name = sample->name;
        one.header = true;
        one.sample = std::move(*sample);
        one.more = t.rows > sampleRows;
        out.push_back(std::move(one));
    }
    return out;
}

std::optional<Table> readFitsTable(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    std::vector<FitsTable> tables;
    if (!open(bytes, &tables, error)) return std::nullopt;
    if (which >= tables.size()) return *error = "the file has no such table", std::nullopt;
    return tableOf(tables[which], tables[which].rows, options, notes, error);
}

std::optional<Table> readFitsExtension(std::string_view bytes, std::size_t number, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::size_t* rows, std::string* error) {
    std::vector<FitsTable> tables;
    if (!open(bytes, &tables, error)) return std::nullopt;
    for (const FitsTable& t : tables)
        if (number == 0 || t.number == number) return *rows = t.rows, tableOf(t, std::min(t.rows, most), options, notes, error);
    return *error = "the FITS file has no table " + std::to_string(number), std::nullopt;
}

}  // namespace calculate_plot::tables
