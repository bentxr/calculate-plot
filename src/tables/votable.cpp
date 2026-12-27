// VOTables (the IVOA's VOTable 1.5, and the earlier ones): XML with tables whose rows are elements, or a stream of bytes.
#include "support/base64.hpp"
#include "support/xml.hpp"
#include "tables/file_tables.hpp"
#include "tables/text_file.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <limits>

namespace calculate_plot::tables {

namespace {

constexpr std::int64_t kMostParts = 256;  // elements of a cell that become columns of their own
constexpr std::size_t kMostFields = 10000;
constexpr std::uint64_t kMostCells = std::uint64_t(1) << 28, kCellsOfAnyFile = std::uint64_t(1) << 24;

bool isSpace(char c) { return c == ' ' || c == '\t' || c == '\n' || c == '\r'; }

// A text of several lines, as a document sets it, in one
std::string inOneLine(std::string_view text) {
    std::string out;
    for (const char c : text) {
        if (!isSpace(c)) out += c;
        else if (!out.empty() && out.back() != ' ') out += ' ';
    }
    if (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

struct Datatype {
    const char* name;
    char type;           // with the letters of FITS, and U for unicodeChar
    std::size_t width;   // bytes of an element
};
constexpr Datatype kDatatypes[] = {{"boolean", 'L', 1}, {"bit", 'X', 0}, {"unsignedByte", 'B', 1}, {"short", 'I', 2}, {"int", 'J', 4}, {"long", 'K', 8}, {"char", 'A', 1},
                                   {"unicodeChar", 'U', 2}, {"float", 'E', 4}, {"double", 'D', 8}, {"floatComplex", 'C', 8}, {"doubleComplex", 'M', 16}};

struct Field {
    std::string name, id, unit, description, ucd, datatype, arraysize, xtype;
    std::string null;  // as it is written
    char type = 0;     // 0: none that is known
    std::size_t width = 0;
    std::int64_t elements = 1;  // of a cell, when each has as many
    bool variable = false;      // each cell says how many it has
    bool readable = false;      // a column can hold it, or a column for each element

    bool isText() const { return type == 'A' || type == 'U'; }
    std::size_t parts() const { return isText() || !readable ? 1 : std::size_t(elements); }
};

// The type and the size from their attributes ("3", "2x2", "8*", "*"); one that is not known, or is none, leaves type 0
void understand(Field* f) {
    for (const Datatype& d : kDatatypes)
        if (f->datatype == d.name) f->type = d.type, f->width = d.width;
    std::string_view size = trimmed(f->arraysize);
    if (!size.empty()) {
        if (size.back() == '*') f->variable = true, size.remove_suffix(1);
        while (!size.empty()) {
            const std::size_t end = std::min(size.find('x'), size.size());
            std::int64_t n = 0;
            if (!readInteger(size.substr(0, end), &n) || n < 0 || (n > 0 && f->elements > (std::int64_t(1) << 31) / n)) return void(f->type = 0);
            f->elements *= n;
            size.remove_prefix(std::min(end + 1, size.size()));  // ("8x*" ends in an x here)
        }
    }
    if (f->isText()) f->readable = f->arraysize.find('x') == std::string::npos;
    else f->readable = f->type != 0 && f->type != 'C' && f->type != 'M' && !f->variable && f->elements > 0 && f->elements <= kMostParts;
}

std::uint64_t bigEndian(const char* p, std::size_t width) {
    std::uint64_t v = 0;
    for (std::size_t i = 0; i < width; ++i) v = v << 8 | static_cast<unsigned char>(p[i]);
    return v;
}
template <class To, class From>
To sameBits(From from) {
    static_assert(sizeof(To) == sizeof(From));
    To to;
    std::memcpy(&to, &from, sizeof to);
    return to;
}

// Whole numbers may be written as 0x1F too
bool readWhole(std::string_view text, std::int64_t* value) {
    if (readInteger(text, value)) return true;
    if (text.size() < 3 || text.size() > 18 || text[0] != '0' || (text[1] != 'x' && text[1] != 'X')) return false;
    std::uint64_t v = 0;
    for (const char c : text.substr(2)) {
        const int digit = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        if (digit < 0) return false;
        v = v << 4 | std::uint64_t(digit);
    }
    return *value = std::int64_t(v), true;
}

// What is read of a table: its rows, a cell after another, into the columns that are wanted
class Rows {
public:
    Rows(std::vector<Field> fields, const ReadOptions& options, std::size_t most, std::uint64_t mostCells) : fields_(std::move(fields)), most_(most), mostCells_(mostCells) {
        for (std::size_t f = 0; f < fields_.size(); ++f) {
            firsts_.push_back(parts_.size());
            const std::string& name = fields_[f].name.empty() ? fields_[f].id : fields_[f].name;
            for (std::size_t part = 0; part < fields_[f].parts(); ++part) {
                Part p(typeOf(fields_[f]));
                given_.push_back(fields_[f].parts() == 1 || name.empty() ? name : name + "[" + std::to_string(part) + "]");
                const std::size_t c = parts_.size();
                if (c < options.columns.size()) p.choice = options.columns[c];
                p.field = f;
                wanted_ += p.reads = fields_[f].readable && !p.choice.skip;
                parts_.push_back(std::move(p));
            }
            // (a null of a type is compared as a number: 0x and spaces do not count)
            std::int64_t whole = 0;
            double real = 0;
            const std::string& null = fields_[f].null;
            nulls_.push_back(!null.empty() && readWhole(trimmed(null), &whole) ? std::optional<std::int64_t>(whole) : std::nullopt);
            realNulls_.push_back(!null.empty() && readReal(null, '.', &real) ? std::optional<double>(real) : std::nullopt);
        }
        firsts_.push_back(parts_.size());
    }

    const std::vector<Field>& fields() const { return fields_; }
    std::size_t rows() const { return rows_; }     // that the file has
    bool full() const { return rows_ >= most_; }   // no more are wanted
    std::size_t shortRows = 0;
    std::vector<std::size_t> shortLines;

    // False when the table is too large
    bool endRow() {
        ++rows_;
        return full() || std::uint64_t(rows_) * wanted_ <= mostCells_;
    }

    void missing(std::size_t f) {
        for (std::size_t c = firsts_[f]; c < firsts_[f + 1]; ++c)
            if (parts_[c].reads) parts_[c].column.appendMissing();
    }

    // The text of a cell
    void text(std::size_t f, std::string_view cell) {
        const Field& field = fields_[f];
        cell = trimmed(cell);
        if (field.isText()) {
            Part& p = parts_[firsts_[f]];
            if (p.reads) cell.empty() ? p.column.appendMissing() : void(p.column.appendText(cell));
            return;
        }
        if (cell.empty()) return missing(f);
        for (std::size_t c = firsts_[f]; c < firsts_[f + 1]; ++c) {
            std::string_view one = cell;
            if (field.parts() > 1) {
                // (bits may stand together: 101)
                std::size_t end = 0;
                while (end < cell.size() && !isSpace(cell[end])) ++end;
                if (field.type == 'X') end = std::min<std::size_t>(end, 1);
                one = cell.substr(0, end);
                cell = trimmed(cell.substr(end));
            }
            if (parts_[c].reads) element(f, &parts_[c], one);
        }
    }

    // The bytes of a cell, which `bytes` begins with, and are then taken from it. False when it has not so many.
    bool bytes(std::size_t f, bool null, std::string_view* from) {
        const Field& field = fields_[f];
        std::uint64_t n = std::uint64_t(field.elements);
        if (field.variable) {
            if (from->size() < 4) return false;
            n = bigEndian(from->data(), 4);
            from->remove_prefix(4);
        }
        const std::uint64_t size = field.type == 'X' ? (n + 7) / 8 : n * field.width;
        if (size > from->size()) return false;
        const std::string_view cell = from->substr(0, std::size_t(size));
        from->remove_prefix(std::size_t(size));
        if (full()) return true;
        if (null || cell.empty()) return missing(f), true;
        if (field.isText()) {
            Part& p = parts_[firsts_[f]];
            if (!p.reads) return true;
            std::string storage;
            std::string_view text = field.type == 'U' ? decoded(cell, TextFormat::Encoding::Utf16BigEndian, &storage) : cell;
            text = text.substr(0, text.find('\0'));
            if (text.empty()) p.column.appendMissing();
            else if (field.type == 'U') p.column.appendText(text);
            else p.column.appendText(textOf(text));
            return true;
        }
        for (std::size_t c = firsts_[f]; c < firsts_[f + 1]; ++c)
            if (parts_[c].reads) number(f, &parts_[c].column, cell.data(), c - firsts_[f]);
        return true;
    }

    Table table(std::vector<ImportNote>* notes) {
        const std::vector<std::string> names = columnNames({given_.begin(), given_.end()}, given_.size());
        Table out;
        std::string none;
        for (std::size_t c = 0; c < parts_.size(); ++c) {
            Part& p = parts_[c];
            const Field& f = fields_[p.field];
            if (p.choice.skip) continue;
            p.note.column = names[c];
            if (!f.readable) {
                p.note.kind = ImportNote::Kind::LeftOut, p.note.count = rows_, p.note.example = exampleOf(f.datatype + (f.arraysize.empty() ? "" : "[" + f.arraysize + "]"));
                notes->push_back(std::move(p.note));
                continue;
            }
            // Dates are texts that their type says are dates
            if (f.isText() && !p.choice.type && (f.xtype == "timestamp" || f.xtype == "iso8601" || f.xtype == "adql:TIMESTAMP")) {
                Unconverted left;
                auto times = convertColumn(p.column, ColumnType::Time, &left);
                if (times && left.count == 0) p.column = std::move(*times);
            }
            if (p.choice.type) chooseType(&p.column, *p.choice.type, [](std::size_t row) { return row + 1; }, &p.note);
            if (p.note.count > 0) notes->push_back(std::move(p.note));
            p.column.unit = f.unit;
            p.column.description = f.description + (f.ucd.empty() ? "" : (f.description.empty() ? "" : " ") + ("(" + f.ucd + ")"));
            out.addColumn(names[c], std::move(p.column), &none);
        }
        if (shortRows > 0) {
            ImportNote note;
            note.kind = ImportNote::Kind::ShortRows, note.count = shortRows, note.lines = shortLines;
            notes->push_back(std::move(note));
        }
        return out;
    }

private:
    struct Part {
        explicit Part(ColumnType type) : column(type) {}
        Column column;
        ReadOptions::ColumnChoice choice;
        ImportNote note;
        std::size_t field = 0;
        bool reads = false;
    };

    static ColumnType typeOf(const Field& f) {
        if (f.isText()) return ColumnType::Text;
        if (f.type == 'L' || f.type == 'X') return ColumnType::Boolean;
        return f.type == 'E' || f.type == 'D' ? ColumnType::Real : ColumnType::Integer;
    }

    void element(std::size_t f, Part* p, std::string_view s) {
        std::int64_t whole = 0;
        double real = 0;
        bool truth = false;
        switch (p->column.type()) {
        case ColumnType::Boolean:
            if (s == "1" || s == "0") truth = s == "1";
            else if (s == "T" || s == "t" || s == "F" || s == "f") truth = s == "T" || s == "t";
            else if (s.empty() || s == "?") return p->column.appendMissing();
            else if (!readBoolean(s, &truth)) return unread(p, s);
            p->column.appendBoolean(truth);
            return;
        case ColumnType::Integer:
            if (s.empty()) return p->column.appendMissing();
            if (!readWhole(s, &whole)) return unread(p, s);
            if (nulls_[f] && whole == *nulls_[f]) p->column.appendMissing();
            else p->column.appendInteger(whole);
            return;
        default:
            if (s.empty()) return p->column.appendMissing();
            if (!readReal(s, '.', &real)) return unread(p, s);
            if (fields_[f].type == 'E' && std::isfinite(real)) real = std::strtof(std::string(s).c_str(), nullptr);
            if (realNulls_[f] && real == *realNulls_[f]) p->column.appendMissing();
            else p->column.appendReal(real);
        }
    }

    void unread(Part* p, std::string_view s) {
        p->column.appendMissing();
        p->note.kind = ImportNote::Kind::Unread, p->note.type = p->column.type();
        if (p->note.count++ == 0) p->note.example = exampleOf(s);
        if (p->note.lines.size() < 10) p->note.lines.push_back(rows_ + 1);
    }

    void number(std::size_t f, Column* column, const char* cell, std::size_t part) {
        const Field& field = fields_[f];
        const char* p = cell + part * field.width;
        std::int64_t whole = 0;
        double real = 0;
        switch (field.type) {
        case 'X':
            // (one alone is any bit of its byte: programs differ)
            column->appendBoolean(field.elements == 1 ? *cell != 0 : (static_cast<unsigned char>(cell[part / 8]) >> (7 - part % 8) & 1) != 0);
            return;
        case 'L':
            if (std::strchr("Tt1", *p) && *p) column->appendBoolean(true);
            else if (std::strchr("Ff0", *p) && *p) column->appendBoolean(false);
            else column->appendMissing();
            return;
        case 'E':
        case 'D':
            real = field.type == 'E' ? double(sameBits<float>(std::uint32_t(bigEndian(p, 4)))) : sameBits<double>(bigEndian(p, 8));
            if (realNulls_[f] && real == *realNulls_[f]) column->appendMissing();
            else column->appendReal(real);
            return;
        case 'B': whole = static_cast<unsigned char>(*p); break;
        case 'I': whole = static_cast<std::int16_t>(bigEndian(p, 2)); break;
        case 'J': whole = static_cast<std::int32_t>(bigEndian(p, 4)); break;
        default: whole = static_cast<std::int64_t>(bigEndian(p, 8)); break;
        }
        if (nulls_[f] && whole == *nulls_[f]) column->appendMissing();
        else column->appendInteger(whole);
    }

    std::vector<Field> fields_;
    std::vector<Part> parts_;           // the columns, those of a field together
    std::vector<std::size_t> firsts_;   // the first of each field's, and the end
    std::vector<std::string> given_;
    std::vector<std::optional<std::int64_t>> nulls_;
    std::vector<std::optional<double>> realNulls_;
    std::size_t rows_ = 0, most_;
    std::uint64_t wanted_ = 0, mostCells_;
};

struct Found {
    Table table;
    std::size_t rows = 0;
};

// The whole document, of which `which` is read (every table when it is nothing), at most `most` rows of each
class Reading {
public:
    Reading(std::string_view bytes, std::optional<std::size_t> which, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes)
        : bytes_(bytes), which_(which), most_(most), options_(options), notes_(notes) {}

    // The tables that were read; false with the reason, or "" when it was stopped
    bool read(std::vector<Found>* out, std::string* error) {
        support::XmlHandler h;
        h.documentType = true;  // (those of version 1.0 have one)
        h.start = [this](std::string_view name, const support::XmlAttributes& a) { return start(name, a); };
        h.end = [this](std::string_view name) { return end(name); };
        h.text = [this](std::string_view text) {
            if (collects_) text_ += text;
            else if (streams_) std::copy_if(text.begin(), text.end(), std::back_inserter(stream_), [](char c) { return !isSpace(c); });
        };
        if (options_.progress) h.read = [this](std::size_t done) { return options_.progress(double(done) / double(bytes_.size())) || (stopped_ = true, false); };
        std::string why;
        const bool whole = support::readXml(bytes_, h, &why);
        if (stopped_) return *error = "", false;
        if (!error_.empty()) return *error = error_, false;
        if (!whole) return *error = "this VOTable is damaged: " + why, false;
        for (std::size_t i = 0; i < found_.size(); ++i) {
            std::vector<Parameter>& all = found_[i].table.parameters;
            for (std::size_t s = scopeOf_[i];; s = scopes_[s].parent) {
                all.insert(all.end(), scopes_[s].parameters.begin(), scopes_[s].parameters.end());
                if (s == 0) break;
            }
        }
        *out = std::move(found_);
        if (number_ == 0) return *error = refusedBy_.empty() ? "this VOTable has no tables" : "this VOTable has no tables: " + exampleOf(refusedBy_), false;
        return true;
    }

private:
    struct Scope {  // the document, a resource or a table: what is said of it
        std::size_t parent = 0;
        std::vector<Parameter> parameters;
    };

    bool fail(const std::string& why) {
        if (error_.empty()) error_ = "this VOTable is damaged: " + why;
        return false;
    }
    std::string tableName() const { return "'" + name_ + "'"; }

    bool start(std::string_view name, const support::XmlAttributes& a) {
        const std::string above = path_.empty() ? "" : path_.back();
        path_.emplace_back(name);
        if (path_.size() == 1 && name != "VOTABLE") return fail("it does not begin with VOTABLE");
        if (name == "TD") {
            text_.clear();
            collects_ = above == "TR" && rows_ && !rows_->full();
            return true;
        }
        if (name == "TR") return cell_ = 0, true;
        collects_ = false;
        if (name == "RESOURCE" || name == "TABLE") {
            scopes_.push_back({scope_, {}});
            scope_ = scopes_.size() - 1;
        }
        if (name == "TABLE") {
            if (inTable_) return fail("a table is within another");
            inTable_ = true;
            fields_.clear(), rows_.reset(), fits_.reset(), stream_.clear();
            name_ = inOneLine(a.find("name") ? a.get("name") : a.get("ID"));
            id_ = a.get("ID");
            // (one that refers to another has its columns)
            const std::string_view ref = a.get("ref");
            for (const auto& [id, fields] : described_)
                if (!ref.empty() && id == ref) fields_ = fields;
        } else if (name == "FIELD" && above == "TABLE") {
            if (rows_) return fail("a column of " + tableName() + " comes after the rows");
            if (fields_.size() == kMostFields) return fail("the table " + tableName() + " has too many columns");
            Field f;
            f.name = a.get("name"), f.id = a.get("ID"), f.unit = a.get("unit"), f.ucd = a.get("ucd"), f.datatype = a.get("datatype"), f.arraysize = a.get("arraysize"), f.xtype = a.get("xtype");
            understand(&f);
            fields_.push_back(std::move(f));
        } else if (name == "VALUES" && above == "FIELD" && !fields_.empty()) {
            if (const char* null = a.find("null")) fields_.back().null = null;
        } else if (name == "PARAM" || name == "INFO") {
            said_.push_back({scope_, {inOneLine(a.find("name") ? a.get("name") : a.get("ID")), std::string(trimmed(a.get("value"))), std::string(a.get("unit")), ""}});
            if (name == "INFO") text_.clear(), collects_ = true;
        } else if (name == "COOSYS") {
            std::string more;
            for (const char* key : {"epoch", "equinox"})
                if (const char* v = a.find(key)) more += (more.empty() ? "" : ", ") + (std::string(key) + " " + v);
            scopes_[scope_].parameters.push_back({"COOSYS", std::string(a.get("system")), "", more});
        } else if (name == "TIMESYS") {
            scopes_[scope_].parameters.push_back({"TIMESYS", std::string(a.get("timeorigin")), "", inOneLine(std::string(a.get("timescale")) + " " + std::string(a.get("refposition")))});
        } else if (name == "DESCRIPTION") {
            text_.clear(), collects_ = true;
        } else if (name == "DATA" && inTable_) {
            begin();
        } else if (name == "FITS" && inTable_) {
            std::int64_t number = 0;
            fits_ = readInteger(a.get("extnum"), &number) && number >= 0 ? std::size_t(number) : 0;
        } else if (name == "STREAM" && inTable_ && rows_) {
            if (a.find("href")) return error_ = "the rows of " + tableName() + " are not in this VOTable but at " + exampleOf(a.get("href")), false;
            streams_ = isWanted() && (above == "BINARY" || above == "BINARY2" || above == "FITS");
            flags_ = above == "BINARY2";
            if (streams_ && a.get("encoding") != "base64") return error_ = "the rows of " + tableName() + " are encoded in a way that is not read: '" + exampleOf(a.get("encoding")) + "'", false;
            stream_.clear();
        }
        return true;
    }

    bool isWanted() const { return !which_ || *which_ == number_; }

    void begin() {
        rows_.emplace(fields_, options_, isWanted() ? most_ : 0, std::min(kMostCells, kCellsOfAnyFile + bytes_.size()));
    }

    bool end(std::string_view name) {
        if (name == "TD") {
            if (path_.size() > 1 && path_[path_.size() - 2] == "TR" && rows_) {
                if (cell_ >= rows_->fields().size()) return fail("row " + std::to_string(rows_->rows() + 1) + " of " + tableName() + " has more cells than there are columns");
                if (!rows_->full()) rows_->text(cell_, text_);
                ++cell_;
            }
            collects_ = false;
            return path_.pop_back(), true;
        }
        path_.pop_back();
        const std::string above = path_.empty() ? "" : path_.back();
        if (name == "TR" && rows_) {
            if (cell_ < rows_->fields().size() && !rows_->full()) {
                if (++rows_->shortRows, rows_->shortLines.size() < 10) rows_->shortLines.push_back(rows_->rows() + 1);
                for (; cell_ < rows_->fields().size(); ++cell_) rows_->missing(cell_);
            }
            if (!rows_->endRow()) return error_ = "the table " + tableName() + " is too large", false;
            return true;
        }
        if (name == "DESCRIPTION" && collects_) {
            const std::string text = inOneLine(text_);
            if (above == "FIELD" && !fields_.empty()) fields_.back().description = text;
            else if (above == "PARAM" && !said_.empty()) said_.back().second.description = text;
            else if ((above == "TABLE" || above == "RESOURCE" || above == "VOTABLE") && !text.empty()) scopes_[scope_].parameters.push_back({"DESCRIPTION", text, "", ""});
        } else if ((name == "PARAM" || name == "INFO") && !said_.empty()) {
            auto [scope, parameter] = std::move(said_.back());
            said_.pop_back();
            if (name == "INFO") {
                parameter.description = inOneLine(text_);
                if (parameter.name == "QUERY_STATUS" && parameter.value == "ERROR") refusedBy_ = parameter.description;
            }
            scopes_[scope].parameters.push_back(std::move(parameter));
        } else if (name == "STREAM" && streams_) {
            streams_ = false;
            auto decoded = support::decodeBase64(stream_ + std::string((4 - stream_.size() % 4) % 4, '='));  // (some leave the end out)
            if (!decoded) return fail("the rows of " + tableName() + " are not base64");
            stream_ = std::move(*decoded);
            if (fits_ ? !readFits() : !readStream()) return false;
        } else if (name == "TABLE" && inTable_) {
            endTable();
        } else if (name == "RESOURCE") {
            scope_ = scopes_[scope_].parent;
        }
        collects_ = false;
        return true;
    }

    // The rows of a stream: a cell after another, and before each row of BINARY2 a bit for each cell, 1 where it is missing
    bool readStream() {
        const std::vector<Field>& fields = rows_->fields();
        for (const Field& f : fields)
            if (f.type == 0) return fail("column '" + f.name + "' has a type that is none: '" + exampleOf(f.datatype + "', '" + f.arraysize) + "'");
        std::string_view left = stream_;
        while (!left.empty()) {
            const std::string_view flags = left.substr(0, flags_ ? (fields.size() + 7) / 8 : 0);
            const std::size_t before = left.size();
            bool whole = !flags_ || flags.size() == (fields.size() + 7) / 8;
            left.remove_prefix(flags.size());
            for (std::size_t f = 0; f < fields.size() && whole; ++f) whole = rows_->bytes(f, flags_ && (static_cast<unsigned char>(flags[f / 8]) >> (7 - f % 8) & 1), &left);
            if (!whole) return fail("the rows of " + tableName() + " are cut short");
            if (left.size() == before) return fail("the rows of " + tableName() + " are of no columns");
            if (!rows_->endRow()) return error_ = "the table " + tableName() + " is too large", false;
        }
        stream_ = std::string();
        return true;
    }

    bool readFits() {
        std::string why;
        Found f;
        auto table = readFitsExtension(stream_, *fits_, most_, options_, notes_, &f.rows, &why);
        if (!table) return error_ = why.empty() ? "" : "the rows of " + tableName() + ": " + why, stopped_ = why.empty(), false;
        // What the VOTable says of the columns
        for (const std::string& name : table->columnNames()) {
            const std::string whole = name.substr(0, name.find('['));
            for (const Field& field : fields_) {
                if (field.name != name && field.name != whole) continue;
                const Column& c = *table->column(name);
                table->describeColumn(name, field.unit.empty() ? c.unit : field.unit, field.description.empty() ? c.description : field.description);
                break;
            }
        }
        f.table = std::move(*table);
        fromFits_ = std::move(f);
        return true;
    }

    void endTable() {
        if (!id_.empty()) described_.emplace_back(id_, fields_);
        if (!fields_.empty()) {
            if (isWanted()) {
                if (!rows_) begin();
                Found f;
                if (fromFits_) f = std::move(*fromFits_);
                else f.rows = rows_->rows(), f.table = rows_->table(notes_);
                f.table.name = name_;
                found_.push_back(std::move(f));
                scopeOf_.push_back(scope_);
            }
            ++number_;
        }
        fromFits_.reset(), rows_.reset();
        inTable_ = false;
        scope_ = scopes_[scope_].parent;
    }

    const std::string_view bytes_;
    const std::optional<std::size_t> which_;
    const std::size_t most_;
    const ReadOptions& options_;
    std::vector<ImportNote>* notes_;

    std::vector<std::string> path_;  // the elements that this one is within, and it
    std::vector<Scope> scopes_ = std::vector<Scope>(1);
    std::size_t scope_ = 0;
    std::vector<std::pair<std::size_t, Parameter>> said_;  // the PARAM or INFO that is being read
    std::vector<std::pair<std::string, std::vector<Field>>> described_;
    std::string text_, error_, refusedBy_;
    bool collects_ = false, stopped_ = false;

    bool inTable_ = false;
    std::string name_, id_;
    std::vector<Field> fields_;
    std::optional<Rows> rows_;
    std::size_t cell_ = 0, number_ = 0;
    std::string stream_;
    bool streams_ = false, flags_ = false;
    std::optional<std::size_t> fits_;
    std::optional<Found> fromFits_;
    std::vector<Found> found_;
    std::vector<std::size_t> scopeOf_;
};

}  // namespace

bool isVotable(std::string_view bytes) {
    bytes = bytes.substr(0, 65536);
    if (bytes.substr(0, 3) == "\xEF\xBB\xBF") bytes.remove_prefix(3);
    for (;;) {
        bytes.remove_prefix(std::size_t(std::find_if_not(bytes.begin(), bytes.end(), isSpace) - bytes.begin()));
        const std::string_view ends = bytes.substr(0, 4) == "<!--" ? "-->" : bytes.substr(0, 2) == "<?" ? "?>" : bytes.substr(0, 9) == "<!DOCTYPE" ? ">" : "";
        if (ends.empty()) break;
        std::size_t end = bytes.find(ends);
        if (ends == ">" && bytes.find('[') < end) end = bytes.find(ends, bytes.find(']'));  // (what it declares is within brackets)
        if (end == std::string_view::npos) return false;
        bytes.remove_prefix(end + ends.size());
    }
    if (bytes.empty() || bytes[0] != '<') return false;
    std::string_view name = bytes.substr(1, bytes.find_first_of(" \t\r\n>/", 1) - 1);
    if (const std::size_t colon = name.find(':'); colon != std::string_view::npos) name.remove_prefix(colon + 1);
    return name == "VOTABLE";
}

std::optional<std::vector<TableInFile>> tablesInVotable(std::string_view bytes, std::size_t sampleRows, std::string* error) {
    std::vector<Found> found;
    std::vector<ImportNote> none;
    const ReadOptions asItIs;
    if (!Reading(bytes, std::nullopt, sampleRows, asItIs, &none).read(&found, error)) return std::nullopt;
    std::vector<TableInFile> out;
    for (Found& f : found) {
        TableInFile one;
        one.name = f.table.name;
        one.header = true;
        one.more = f.rows > sampleRows;
        one.sample = std::move(f.table);
        out.push_back(std::move(one));
    }
    return out;
}

std::optional<Table> readVotable(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    std::vector<Found> found;
    if (!Reading(bytes, which, std::numeric_limits<std::size_t>::max(), options, notes).read(&found, error)) return std::nullopt;
    if (found.empty()) return *error = "the file has no such table", std::nullopt;
    return std::move(found[0].table);
}

}  // namespace calculate_plot::tables
