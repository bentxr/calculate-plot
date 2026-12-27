// Excel workbooks (.xlsx: ECMA-376, a zip archive of XML documents).
#include "calculate-plot/tables.hpp"
#include "support/c_locale.hpp"
#include "support/xml.hpp"
#include "tables/text_file.hpp"
#include "tables/values.hpp"
#include "tables/zip.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <map>
#include <set>

namespace calculate_plot {

namespace {

using support::XmlAttributes;
using support::XmlHandler;

constexpr std::size_t kSampleRows = 200;
constexpr std::size_t kNoteRows = 10;
constexpr std::size_t kProgressRows = 4096;
constexpr std::uint64_t kMostCells = std::uint64_t(1) << 28;  // of a table, missing ones too
constexpr int kMostColumns = 16384;                           // of a sheet
constexpr double kMilliseconds = 86400000;                    // of a day
constexpr double kExact = 9007199254740992.0;                 // 2 ** 53: whole numbers up to it are doubles

struct Cell {
    enum class Kind : std::uint8_t { Number, Date, Boolean, Text, Error } kind = Kind::Number;
    std::uint32_t row = 0;  // among those that have values
    union {
        double number;       // of a date, the days as they are written
        std::uint32_t text;  // its place for Sheet::text, an error's too
    };
    Cell() : number(0) {}
};

struct Sheet {
    std::map<int, std::vector<Cell>> columns;  // by their place in the sheet
    std::vector<std::uint32_t> rows;           // the numbers, from 1, of those that have values
    const std::vector<std::string>* shared = nullptr;  // the workbook's texts,
    std::vector<std::string> own;                      // and after them the sheet's
    const std::string& text(std::uint32_t place) const { return place < shared->size() ? (*shared)[place] : own[place - shared->size()]; }
    bool from1904 = false;
    bool more = false;
};

struct SheetEntry {
    std::string name, part;
    bool hidden = false;
};

// "BC12" -> 54; -1 when it does not begin with a column
int columnOf(std::string_view reference) {
    int column = 0;
    std::size_t i = 0;
    for (; i < reference.size() && i < 4 && reference[i] >= 'A' && reference[i] <= 'Z'; ++i) column = column * 26 + (reference[i] - 'A' + 1);
    return i == 0 || column > kMostColumns ? -1 : column - 1;
}

// The text without its escapes: _x000D_ is the character of that number
std::string unescaped(const std::string& text) {
    std::string out;
    for (std::size_t i = 0; i < text.size(); ++i) {
        std::uint32_t c = 0;
        bool escape = i + 6 < text.size() && text[i] == '_' && text[i + 1] == 'x' && text[i + 6] == '_';
        for (std::size_t k = i + 2; escape && k < i + 6; ++k) {
            const char h = text[k];
            const int digit = h >= '0' && h <= '9' ? h - '0' : h >= 'A' && h <= 'F' ? h - 'A' + 10 : h >= 'a' && h <= 'f' ? h - 'a' + 10 : -1;
            escape = digit >= 0;
            c = c * 16 + std::uint32_t(digit);
        }
        if (!escape || (c >= 0xD800 && c < 0xE000)) {
            out += text[i];
            continue;
        }
        if (c < 0x80) out += char(c);
        else if (c < 0x800) out += char(0xC0 | c >> 6), out += char(0x80 | (c & 0x3F));
        else out += char(0xE0 | c >> 12), out += char(0x80 | (c >> 6 & 0x3F)), out += char(0x80 | (c & 0x3F));
        i += 6;
    }
    return out;
}

// Whether a number's format shows a date: a letter of one outside quotes, brackets and escapes. One of elapsed time, [h], does not.
bool isDateFormat(std::string_view format) {
    bool date = false;
    for (std::size_t i = 0; i < format.size() && format[i] != ';'; ++i) {
        const char c = format[i];
        if (c == '\\' || c == '_' || c == '*') {
            ++i;
        } else if (c == '"' || c == '[') {
            const std::size_t end = format.find(c == '"' ? '"' : ']', i + 1);
            if (end == std::string_view::npos) return date;
            const std::string_view inside = format.substr(i + 1, end - i - 1);
            if (c == '[' && !inside.empty() && (inside.find_first_not_of("hH") == std::string_view::npos || inside.find_first_not_of("mM") == std::string_view::npos ||
                                                inside.find_first_not_of("sS") == std::string_view::npos))
                return false;
            i = end;
        } else if (format.compare(i, 7, "General") == 0) {
            i += 6;
        } else if (std::string_view("yYmMdDhHsS").find(c) != std::string_view::npos) {
            date = true;
        }
    }
    return date;
}
// (46 is [h]:mm:ss)
bool isDateFormat(int builtIn) {
    return (builtIn >= 14 && builtIn <= 22) || (builtIn >= 27 && builtIn <= 36) || builtIn == 45 || builtIn == 47 || (builtIn >= 50 && builtIn <= 58);
}

int integerOf(std::string_view text, int otherwise) {
    std::int64_t value = 0;
    return tables::readInteger(text, &value) && value >= 0 && value <= std::numeric_limits<int>::max() ? int(value) : otherwise;
}

// The day that is number 0, from 1970, and the moment of a cell. The system of 1900 counts a 29 February that did not exist:
// the days before it are one more from the start, and it is taken for the 28th.
std::optional<std::int64_t> moment(double days, bool from1904) {
    double whole = std::floor(days);
    const double part = std::nearbyint((days - whole) * kMilliseconds);
    if (from1904) whole -= 24107;
    else whole -= whole >= 0 && whole < 60 ? 25568 : 25569;
    const double milliseconds = whole * kMilliseconds + part;
    if (!(std::fabs(milliseconds) < 9223372036854.0)) return std::nullopt;  // (what nanoseconds hold in 64 bits)
    return std::int64_t(milliseconds) * 1000000;
}

class Workbook {
public:
    bool open(std::string_view bytes) {
        if (bytes.substr(0, 4) == "\xD0\xCF\x11\xE0") return fail("this workbook has a password, or is of an old kind (.xls): save it as .xlsx without a password");
        if (!archive_.open(bytes, &why_)) return fail("this is not a workbook (" + why_ + ")");
        std::string book;
        std::map<std::string, Relation> relations;
        if (!relationsOf("", &relations)) return false;
        for (const auto& [id, r] : relations)
            if (r.type == "officeDocument") book = r.part;
        if (book.empty()) return fail("this is not a workbook");
        if (book.size() > 4 && book.compare(book.size() - 4, 4, ".bin") == 0) return fail("this workbook is of a kind that is not read (.xlsb): save it as .xlsx");
        if (!relationsOf(book, &relations)) return false;
        bool isWorkbook = false;
        XmlHandler h;
        h.start = [&](std::string_view name, const XmlAttributes& a) {
            if (name == "workbook") isWorkbook = true;
            if (name == "workbookPr") from1904_ = isTrue(a.get("date1904"));
            if (name != "sheet") return true;
            const char* id = a.findQualified("id");
            const auto r = relations.find(id ? id : "");
            // (a sheet may be only a chart)
            if (r != relations.end() && r->second.type == "worksheet") sheets.push_back({std::string(a.get("name")), r->second.part, !a.get("state").empty() && a.get("state") != "visible"});
            return true;
        };
        if (!read(book, h)) return false;
        if (!isWorkbook) return fail("this is not a workbook");
        for (const auto& [id, r] : relations) {
            if (r.type == "styles" && !styles(r.part)) return false;
            if (r.type == "sharedStrings") sharedPart_ = r.part;
        }
        return true;
    }

    // Up to `most` rows that have values
    bool sheet(std::size_t which, std::size_t most, const std::function<bool(double)>& progress, Sheet* out) {
        if (!sharedPart_.empty() && !shared()) return false;
        out->from1904 = from1904_;
        out->shared = &sharedTexts_;
        std::vector<std::pair<int, Cell>> row;
        std::string value, format, reference;
        std::uint32_t number = 0, expected = 0;
        int column = -1, style = 0, phonetic = 0;
        bool inCell = false, inText = false, stopped = false, tooLarge = false;
        const auto text = [&](Cell* c, const std::string& s) {
            c->text = std::uint32_t(sharedTexts_.size() + out->own.size());
            out->own.push_back(s);
        };
        XmlHandler h;
        h.start = [&](std::string_view name, const XmlAttributes& a) {
            if (name == "dimension") {
                const std::string_view area = a.get("ref"), last = area.substr(std::min(area.size(), area.find(':') + 1));
                expected = std::uint32_t(integerOf(last.substr(std::min(last.size(), last.find_first_of("0123456789"))), 0));
            } else if (name == "row") {
                number = std::uint32_t(integerOf(a.get("r"), int(std::min<std::uint32_t>(number, 0x7FFFFFFE)) + 1));
                column = -1;
                row.clear();
            } else if (name == "c") {
                inCell = true;
                const int given = columnOf(a.get("r"));
                column = given >= 0 ? given : column + 1;
                format = a.get("t");
                style = integerOf(a.get("s"), 0);
                value.clear();
            } else if (name == "rPh") {
                ++phonetic;  // how a text is read aloud
            } else if (inCell && phonetic == 0 && (name == "v" || name == "t")) {
                inText = true;
            }
            return true;
        };
        h.text = [&](std::string_view s) {
            if (inText) value += s;
        };
        h.end = [&](std::string_view name) {
            if (name == "v" || name == "t") inText = false;
            if (name == "rPh") --phonetic;
            if (name == "sheetData") return false;  // (what follows is no data)
            if (name == "c") {
                inCell = false;
                Cell c;
                if (column < kMostColumns && cell(value, format, style, text, &c)) row.emplace_back(column, c);
            }
            if (name != "row" || row.empty()) return true;
            if (out->rows.size() == most) return out->more = true, false;
            // (a column given twice in a row keeps the first)
            std::stable_sort(row.begin(), row.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            for (std::size_t i = 0; i < row.size(); ++i) {
                if (i > 0 && row[i].first == row[i - 1].first) continue;
                row[i].second.row = std::uint32_t(out->rows.size());
                out->columns[row[i].first].push_back(row[i].second);
            }
            out->rows.push_back(number);
            tooLarge = std::uint64_t(out->rows.size()) * out->columns.size() > kMostCells;
            if (progress && out->rows.size() % kProgressRows == 0) stopped = !progress(0.9 * std::min(1.0, double(out->rows.size()) / std::max<double>(expected, double(out->rows.size()))));
            return !stopped && !tooLarge;
        };
        if (!read(sheets[which].part, h)) return false;
        if (tooLarge) return fail("the sheet '" + sheets[which].name + "' is too large");
        return !stopped || fail("");
    }

    std::vector<SheetEntry> sheets;
    const std::string& why() const { return why_; }

private:
    struct Relation {
        std::string type, part;
    };

    bool fail(const std::string& why) { return why_ = why, false; }

    static bool isTrue(std::string_view s) { return s == "1" || s == "true" || s == "on"; }

    bool read(const std::string& part, const XmlHandler& h) {
        std::string document;
        if (!archive_.read(part, &document, &why_)) return fail("this workbook is damaged: " + why_);
        return support::readXml(document, h, &why_) || fail("this workbook is damaged: " + part + ", " + why_);
    }

    // The parts that one names, by their ids; "" is the whole package
    bool relationsOf(const std::string& part, std::map<std::string, Relation>* out) {
        const std::size_t slash = part.rfind('/');
        const std::string folder = slash == std::string::npos ? "" : part.substr(0, slash + 1), file = folder + "_rels/" + part.substr(folder.size()) + ".rels";
        out->clear();
        std::uint64_t size = 0;
        if (!archive_.size(file, &size)) return part.empty() ? fail("this is not a workbook (the archive has no '_rels/.rels')") : true;
        XmlHandler h;
        h.start = [&](std::string_view name, const XmlAttributes& a) {
            if (name != "Relationship" || a.get("TargetMode") == "External") return true;
            const std::string_view type = a.get("Type");
            (*out)[std::string(a.get("Id"))] = {std::string(type.substr(type.rfind('/') + 1)), resolved(folder, a.get("Target"))};
            return true;
        };
        return read(file, h);
    }

    // "worksheets/sheet1.xml" or "../x.xml" from a folder, "/xl/x.xml" from the package
    static std::string resolved(std::string_view folder, std::string_view target) {
        std::string path;
        if (!target.empty() && target[0] == '/') target.remove_prefix(1);
        else path = folder;
        while (!target.empty()) {
            const std::size_t end = std::min(target.find('/'), target.size());
            const std::string_view step = target.substr(0, end);
            const bool last = end == target.size();
            target.remove_prefix(last ? end : end + 1);
            if (step == "..") {
                if (!path.empty()) path.pop_back();
                path.resize(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1);
            } else if (step != ".") {
                path += step;
                if (!last) path += '/';
            }
        }
        return path;
    }

    bool styles(const std::string& part) {
        std::map<int, bool> custom;
        bool ofCells = false;
        XmlHandler h;
        h.start = [&](std::string_view name, const XmlAttributes& a) {
            if (name == "cellXfs") ofCells = true;
            if (name == "numFmt") custom[integerOf(a.get("numFmtId"), -1)] = isDateFormat(a.get("formatCode"));
            if (name == "xf" && ofCells) {
                const int id = integerOf(a.get("numFmtId"), 0);
                const auto own = custom.find(id);
                isDate_.push_back(own != custom.end() ? own->second : isDateFormat(id));
            }
            return true;
        };
        h.end = [&](std::string_view name) { return name != "cellXfs"; };
        return read(part, h);
    }

    bool shared() {
        std::string text;
        bool inText = false;
        int phonetic = 0;
        XmlHandler h;
        h.start = [&](std::string_view name, const XmlAttributes&) {
            if (name == "si") text.clear();
            if (name == "rPh") ++phonetic;
            inText = name == "t" && phonetic == 0;
            return true;
        };
        h.text = [&](std::string_view s) {
            if (inText) text += s;
        };
        h.end = [&](std::string_view name) {
            inText = false;
            if (name == "rPh") --phonetic;
            if (name == "si") sharedTexts_.push_back(unescaped(text));
            return true;
        };
        const std::string part = std::move(sharedPart_);
        sharedPart_.clear();  // (it is read once)
        return read(part, h);
    }

    // False when it has no value
    template <class AddText>
    bool cell(const std::string& value, const std::string& type, int style, const AddText& addText, Cell* c) const {
        if (value.empty()) return false;
        if (type == "s") {
            const int place = integerOf(value, -1);
            if (place < 0 || std::size_t(place) >= sharedTexts_.size() || sharedTexts_[std::size_t(place)].empty()) return false;
            c->kind = Cell::Kind::Text;
            c->text = std::uint32_t(place);
        } else if (type == "str" || type == "inlineStr") {
            c->kind = Cell::Kind::Text;
            addText(c, unescaped(value));
        } else if (type == "e") {
            c->kind = Cell::Kind::Error;
            addText(c, value);
        } else if (type == "b") {
            c->kind = Cell::Kind::Boolean;
            c->number = isTrue(value);
        } else if (type == "d") {
            std::int64_t nanoseconds = 0;
            bool zone = false;
            if (!tables::readTime(value, &nanoseconds, &zone)) {
                c->kind = Cell::Kind::Text;
                addText(c, value);
                return true;
            }
            const double milliseconds = double(nanoseconds / 1000000);
            double days = milliseconds / kMilliseconds + (from1904_ ? 24107 : 25569);
            if (!from1904_ && days < 61) days -= 1;
            c->kind = Cell::Kind::Date;
            c->number = days;
        } else {
            double number = 0;
            if (!tables::readReal(value, '.', &number)) return false;
            c->kind = std::size_t(style) < isDate_.size() && isDate_[std::size_t(style)] ? Cell::Kind::Date : Cell::Kind::Number;
            c->number = number;
        }
        return true;
    }

    tables::ZipReader archive_;
    bool from1904_ = false;
    std::vector<bool> isDate_;  // by the cells' styles
    std::string sharedPart_;
    std::vector<std::string> sharedTexts_;
    std::string why_;
};

void add(ImportNote* note, std::uint32_t row, const std::string& example) {
    if (note->count++ == 0) note->example = tables::exampleOf(example);
    if (note->lines.size() < kNoteRows) note->lines.push_back(row);
}

std::string textOf(const Cell& c, const Sheet& sheet) {
    Column one(ColumnType::Real);
    if (c.kind == Cell::Kind::Text || c.kind == Cell::Kind::Error) return sheet.text(c.text);
    if (c.kind == Cell::Kind::Boolean) return c.number != 0 ? "True" : "False";
    if (c.kind == Cell::Kind::Date)
        if (const auto at = moment(c.number, sheet.from1904)) return tables::writtenTime(*at);
    if (c.number == std::floor(c.number) && std::fabs(c.number) <= kExact) return std::to_string(std::int64_t(c.number));
    one.appendReal(c.number);
    return valueText(one, 0);
}

// A column of `rows` rows from its cells, those from the row `first`
Column columnFrom(const std::vector<Cell>& cells, const Sheet& sheet, std::size_t first, ImportNote* mixed, ImportNote* unread) {
    static const std::vector<std::string> standForMissing = TextFormat().missing;
    using Kind = Cell::Kind;
    std::array<std::size_t, 5> count{};
    std::size_t absent = 0;  // texts that say so, among other values
    bool whole = true, partsOfADay = true;
    const auto saysMissing = [&](const Cell& c) { return c.kind == Kind::Text && std::find(standForMissing.begin(), standForMissing.end(), sheet.text(c.text)) != standForMissing.end(); };
    for (const Cell& c : cells) {
        if (c.row < first) continue;
        ++count[std::size_t(c.kind)];
        absent += saysMissing(c);
        if (c.kind == Kind::Number) whole = whole && c.number == std::floor(c.number) && std::fabs(c.number) <= kExact;
        if (c.kind == Kind::Date) partsOfADay = partsOfADay && c.number >= 0 && c.number < 1;
    }
    const std::size_t numbers = count[std::size_t(Kind::Number)], dates = count[std::size_t(Kind::Date)], booleans = count[std::size_t(Kind::Boolean)];
    const std::size_t values = numbers + dates + booleans, texts = count[std::size_t(Kind::Text)], most = std::max({numbers, dates, booleans});
    const Kind main = most == numbers ? Kind::Number : most == dates ? Kind::Date : Kind::Boolean;
    const ColumnType ofMain = main == Kind::Boolean ? ColumnType::Boolean : main == Kind::Date ? (partsOfADay ? ColumnType::Real : ColumnType::Time) : whole ? ColumnType::Integer : ColumnType::Real;
    const bool isText = values == 0 || most < values || texts > absent;
    Column out(isText ? ColumnType::Text : ofMain);
    // (told when most of the values are of one type)
    const bool tell = isText && values > 0 && most * 2 > values + texts;
    mixed->kind = ImportNote::Kind::MixedColumn, mixed->type = ofMain;
    unread->kind = ImportNote::Kind::Unread, unread->type = out.type();
    std::size_t row = first;
    for (const Cell& c : cells) {
        if (c.row < first) continue;
        for (; row < c.row; ++row) out.appendMissing();
        ++row;
        const std::uint32_t line = sheet.rows[c.row];
        if (c.kind == Kind::Error) {
            add(unread, line, sheet.text(c.text));
            out.appendMissing();
        } else if (isText) {
            out.appendText(textOf(c, sheet));
            if (tell && c.kind != main) add(mixed, line, textOf(c, sheet));
        } else if (c.kind == Kind::Text) {
            out.appendMissing();
        } else if (out.type() == ColumnType::Time) {
            const auto at = moment(c.number, sheet.from1904);
            if (at) out.appendTime(*at);
            else out.appendMissing(), add(unread, line, textOf(c, sheet));
        } else if (out.type() == ColumnType::Integer) {
            out.appendInteger(std::int64_t(c.number));
        } else if (out.type() == ColumnType::Boolean) {
            out.appendBoolean(c.number != 0);
        } else {
            out.appendReal(c.number);
        }
    }
    for (; row < sheet.rows.size(); ++row) out.appendMissing();
    return out;
}

// `header`: whether the first row has the names, and nothing to find it out; it is then what was found
Table tableOf(const Sheet& sheet, std::optional<bool>* header, const ReadOptions& options, std::vector<ImportNote>* notes) {
    if (!*header) {
        *header = sheet.rows.size() > 1;
        for (const auto& [place, cells] : sheet.columns)
            if (cells[0].row == 0 && cells[0].kind != Cell::Kind::Text) *header = false;
    }
    const std::size_t first = **header && !sheet.rows.empty() ? 1 : 0;
    std::vector<std::string> given;
    for (const auto& [place, cells] : sheet.columns) given.push_back(first == 1 && cells[0].row == 0 ? textOf(cells[0], sheet) : std::string());
    const std::vector<std::string> names = tables::columnNames({given.begin(), given.end()}, given.size());
    Table out;
    std::string none;
    std::size_t c = 0;
    for (const auto& [place, cells] : sheet.columns) {
        const ReadOptions::ColumnChoice choice = c < options.columns.size() ? options.columns[c] : ReadOptions::ColumnChoice();
        const std::string& name = names[c++];
        if (choice.skip) continue;
        ImportNote mixed, unread;
        Column column = columnFrom(cells, sheet, first, &mixed, &unread);
        mixed.column = unread.column = name;
        if (choice.type && *choice.type != column.type()) {
            Unconverted left;
            if (auto converted = convertColumn(column, *choice.type, &left)) {
                column = std::move(*converted);
                mixed.count = 0;
                if (left.count > 0) {
                    unread.type = *choice.type;
                    if (unread.count == 0) unread.example = left.example;
                    unread.count += left.count;
                    for (const std::size_t row : left.rows)
                        if (unread.lines.size() < kNoteRows) unread.lines.push_back(sheet.rows[row + first]);
                    std::sort(unread.lines.begin(), unread.lines.end());
                }
            }
        }
        if (mixed.count > 0) notes->push_back(std::move(mixed));
        if (unread.count > 0) notes->push_back(std::move(unread));
        out.addColumn(name, std::move(column), &none);  // (the names are unique and the lengths equal)
    }
    return out;
}

}  // namespace

bool holdsTables(std::string_view bytes) {
    if (bytes.substr(0, 4) == "\xD0\xCF\x11\xE0") return true;  // (to say why it is refused)
    tables::ZipReader archive;
    std::string none;
    std::uint64_t size = 0;
    return bytes.substr(0, 4) == "PK\x03\x04" && archive.open(bytes, &none) && archive.size("[Content_Types].xml", &size);
}

std::optional<std::vector<TableInFile>> tablesIn(std::string_view bytes, const ReadOptions& options, std::string* error) {
    const support::CLocale numbersWithAPoint;
    Workbook book;
    if (!book.open(bytes)) return *error = book.why(), std::nullopt;
    std::vector<TableInFile> out;
    std::vector<ImportNote> none;
    for (std::size_t i = 0; i < book.sheets.size(); ++i) {
        Sheet sheet;
        if (!book.sheet(i, kSampleRows + 1, nullptr, &sheet)) return *error = book.why(), std::nullopt;
        TableInFile t;
        t.name = book.sheets[i].name;
        t.hidden = book.sheets[i].hidden;
        std::optional<bool> header = options.header;
        t.sample = tableOf(sheet, &header, ReadOptions(), &none);
        t.header = *header;
        t.more = sheet.more || t.sample.rows() > kSampleRows;
        if (t.sample.rows() > kSampleRows) t.sample = t.sample.head(kSampleRows);
        t.sample.name = t.name;
        out.push_back(std::move(t));
    }
    if (out.empty()) return *error = "this workbook has no sheets of cells", std::nullopt;
    return out;
}

std::optional<Table> readTableIn(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    const support::CLocale numbersWithAPoint;
    Workbook book;
    if (!book.open(bytes)) return *error = book.why(), std::nullopt;
    if (which >= book.sheets.size()) return *error = "the workbook has no such sheet", std::nullopt;
    Sheet sheet;
    if (!book.sheet(which, std::numeric_limits<std::uint32_t>::max(), options.progress, &sheet)) return *error = book.why(), std::nullopt;
    std::optional<bool> header = options.header;
    Table out = tableOf(sheet, &header, options, notes);
    out.name = book.sheets[which].name;
    return out;
}

}  // namespace calculate_plot
