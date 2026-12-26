#include "tables/text_file.hpp"

#include "support/c_locale.hpp"
#include "tables/csv.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <set>

namespace calculate_plot::tables {

namespace {

using Encoding = TextFormat::Encoding;
using Row = std::vector<std::string>;

constexpr std::size_t kPreviewRows = 200;
constexpr std::size_t kPreviewBytes = 1 << 20;
constexpr std::size_t kNoteLines = 10;
constexpr std::size_t kExampleBytes = 200;
constexpr std::size_t kProgressRows = 4096;

// The bytes of the UTF-8 character at the start of `s`, 0 when it is not well formed (overlong, a surrogate, cut short)
std::size_t utf8Length(std::string_view s) {
    const auto byte = [&](std::size_t i) { return i < s.size() ? static_cast<unsigned char>(s[i]) : 0u; };
    const unsigned c = byte(0);
    if (c < 0x80) return 1;
    const std::size_t n = c >= 0xC2 && c <= 0xDF ? 2 : c >= 0xE0 && c <= 0xEF ? 3 : c >= 0xF0 && c <= 0xF4 ? 4 : 0;
    for (std::size_t i = 1; i < n; ++i)
        if (byte(i) < 0x80 || byte(i) > 0xBF) return 0;
    if ((c == 0xE0 && byte(1) < 0xA0) || (c == 0xED && byte(1) > 0x9F) || (c == 0xF0 && byte(1) < 0x90) || (c == 0xF4 && byte(1) > 0x8F)) return 0;
    return n;
}

}  // namespace

bool isUtf8(std::string_view s) {
    while (!s.empty()) {
        const std::size_t n = utf8Length(s);
        if (n == 0) return false;
        s.remove_prefix(n);
    }
    return true;
}

namespace {

void appendUtf8(std::string* out, std::uint32_t c) {
    if (c < 0x80) {
        out->push_back(char(c));
    } else if (c < 0x800) {
        out->push_back(char(0xC0 | c >> 6)), out->push_back(char(0x80 | (c & 0x3F)));
    } else if (c < 0x10000) {
        out->push_back(char(0xE0 | c >> 12)), out->push_back(char(0x80 | (c >> 6 & 0x3F))), out->push_back(char(0x80 | (c & 0x3F)));
    } else {
        out->push_back(char(0xF0 | c >> 18)), out->push_back(char(0x80 | (c >> 12 & 0x3F)));
        out->push_back(char(0x80 | (c >> 6 & 0x3F))), out->push_back(char(0x80 | (c & 0x3F)));
    }
}

// Windows-1252 from 0x80 to 0x9F
constexpr std::array<std::uint16_t, 32> kWindows1252 = {
    0x20AC, 0x81, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x8D, 0x017D, 0x8F,
    0x90, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D, 0x017E, 0x0178};

CsvReader readerOf(std::string_view text, const TextFormat& format) {
    CsvReader reader(text, format.delimiter, format.quote, format.comment);
    reader.skipLines(format.skipLines);
    return reader;
}

// The first rows of a text that have fields, each with the comment above it
struct Sample {
    std::vector<Row> rows;
    std::string firstComment;
};
Sample sampleRows(std::string_view text, const TextFormat& format, bool cutShort) {
    Sample out;
    CsvReader reader = readerOf(text, format);
    std::vector<std::string_view> fields;
    while (out.rows.size() < kPreviewRows + 1 && reader.nextRow(&fields)) {
        if (fields.empty()) continue;
        if (out.rows.empty()) out.firstComment = reader.commentBefore();
        out.rows.emplace_back(fields.begin(), fields.end());
    }
    if (cutShort && out.rows.size() > 1 && out.rows.size() < kPreviewRows + 1) out.rows.pop_back();  // (perhaps not whole)
    return out;
}

std::size_t widest(const std::vector<Row>& rows) {
    std::size_t n = 0;
    for (const Row& row : rows) n = std::max(n, row.size());
    return n;
}

// The types of the columns by the rows from `first`; *empty says which columns have no value there
std::vector<ColumnType> typesOf(const std::vector<Row>& rows, std::size_t first, std::size_t columns, const TextFormat& format, std::vector<bool>* empty) {
    std::vector<ColumnType> types;
    empty->clear();
    for (std::size_t c = 0; c < columns; ++c) {
        ColumnScan scan(format.decimalMark);
        for (std::size_t r = first; r < rows.size(); ++r)
            if (c < rows[r].size() && !isMissing(rows[r][c], format)) scan.add(rows[r][c], 0);
        types.push_back(scan.type());
        empty->push_back(scan.empty());
    }
    return types;
}

// The number of fields most rows have, and the share of the rows that have it
struct Agreement {
    std::size_t fields = 0;
    double share = 0;
};
Agreement agreement(const std::vector<Row>& rows) {
    std::map<std::size_t, std::size_t> counts;
    for (const Row& row : rows) ++counts[row.size()];
    Agreement best;
    for (const auto& [fields, count] : counts)
        if (double(count) / double(rows.size()) >= best.share) best = {fields, double(count) / double(rows.size())};
    return best;
}

// The delimiter that splits the most rows into the same number of fields, two or more
char delimiterOf(std::string_view text, TextFormat format, bool cutShort) {
    char best = ',';
    double share = 0.4;  // (a delimiter that most rows do not agree on is not one)
    for (const char candidate : {'\t', ';', '|', ','}) {
        format.delimiter = candidate;
        const Agreement a = agreement(sampleRows(text, format, cutShort).rows);
        if (a.fields > 1 && a.share > share) best = candidate, share = a.share;
    }
    const bool found = share > 0.4;
    // Columns aligned with spaces, if there is a column that is not text: else the spaces are part of a text. Where a
    // comma parts the rows too, it is a decimal one if with it every column is of numbers ("1,5 2").
    if (found && best != ',') return best;
    const auto textColumns = [&](char delimiter, char mark, std::size_t* columns) {
        format.delimiter = delimiter, format.decimalMark = mark;
        const std::vector<Row> rows = sampleRows(text, format, cutShort).rows;
        const Agreement a = agreement(rows);
        *columns = a.share < 0.8 ? 0 : a.fields;
        std::vector<bool> empty;
        const auto types = typesOf(rows, rows.size() > 1 ? 1 : 0, a.fields, format, &empty);
        return std::size_t(std::count(types.begin(), types.end(), ColumnType::Text));
    };
    std::size_t columns;
    if (found) return textColumns(',', '.', &columns) > 0 && textColumns(' ', ',', &columns) == 0 && columns > 1 ? ' ' : best;
    for (const char mark : {'.', ','})
        if (textColumns(' ', mark, &columns) < columns && columns > 1) return ' ';
    return best;
}

// A comma when more fields are numbers with it than with a point
char decimalMarkOf(const std::vector<Row>& rows, char delimiter) {
    if (delimiter == ',') return '.';
    std::size_t commas = 0, points = 0;
    for (const Row& row : rows)
        for (const std::string& field : row) {
            const bool point = isReal(field, '.'), comma = isReal(field, ',');
            points += point && !comma;
            commas += comma && !point;
        }
    return commas > points ? ',' : '.';
}

}  // namespace

Encoding encodingOf(std::string_view bytes) {
    if (bytes.substr(0, 2) == "\xFF\xFE") return Encoding::Utf16LittleEndian;
    if (bytes.substr(0, 2) == "\xFE\xFF") return Encoding::Utf16BigEndian;
    return isUtf8(bytes) ? Encoding::Utf8 : Encoding::Windows1252;
}

std::string_view decoded(std::string_view bytes, Encoding encoding, std::string* storage) {
    storage->clear();
    if (encoding == Encoding::Utf8) return bytes.substr(0, 3) == "\xEF\xBB\xBF" ? bytes.substr(3) : bytes;
    if (encoding == Encoding::Windows1252) {
        for (const char c : bytes) {
            const unsigned char b = static_cast<unsigned char>(c);
            appendUtf8(storage, b >= 0x80 && b < 0xA0 ? kWindows1252[b - 0x80] : b);
        }
        return *storage;
    }
    const std::size_t high = encoding == Encoding::Utf16BigEndian ? 0 : 1;
    const auto unit = [&](std::size_t i) {
        return std::uint32_t(static_cast<unsigned char>(bytes[i + high])) << 8 | static_cast<unsigned char>(bytes[i + 1 - high]);
    };
    std::size_t i = 0;
    for (; i + 1 < bytes.size(); i += 2) {
        std::uint32_t c = unit(i);
        if (i == 0 && c == 0xFEFF) continue;
        if (c >= 0xD800 && c < 0xDC00 && i + 3 < bytes.size() && unit(i + 2) >= 0xDC00 && unit(i + 2) < 0xE000) {
            c = 0x10000 + ((c - 0xD800) << 10) + (unit(i + 2) - 0xDC00);
            i += 2;
        }
        appendUtf8(storage, c >= 0xD800 && c < 0xE000 ? 0xFFFD : c);
    }
    if (i < bytes.size()) appendUtf8(storage, 0xFFFD);
    return *storage;
}

std::string exampleOf(std::string_view text) {
    std::size_t end = std::min(text.size(), kExampleBytes);
    while (end > 0 && end < text.size() && (static_cast<unsigned char>(text[end]) & 0xC0) == 0x80) --end;
    return std::string(text.substr(0, end));
}

void ColumnScan::Misfits::add(std::string_view text, std::size_t line) {
    if (count++ == 0) example = exampleOf(text);
    if (lines.size() < kNoteLines) lines.push_back(line);
}

void ColumnScan::add(std::string_view text, std::size_t line) {
    ++count_;
    text = trimmed(text);
    std::int64_t integer;
    bool boolean, zone;
    if (readInteger(text, &integer)) return notBooleans_.add(text, line), notTimes_.add(text, line);
    notIntegers_.add(text, line);
    if (isReal(text, decimalMark_)) {
        if (text.find_first_not_of("+-0123456789") == std::string_view::npos) tooLong_.add(text, line);
        return notBooleans_.add(text, line), notTimes_.add(text, line);
    }
    notReals_.add(text, line);
    if (readBoolean(text, &boolean)) return notTimes_.add(text, line);
    notBooleans_.add(text, line);
    if (!readTime(text, &integer, &zone)) return notTimes_.add(text, line);
    if (!zone_) zone_ = zone;
    if (*zone_ != zone) notTimes_.add(text, line);
}

ColumnType ColumnScan::type() const {
    if (count_ == 0) return ColumnType::Text;
    if (notIntegers_.count == 0) return ColumnType::Integer;
    if (notReals_.count == 0) return ColumnType::Real;
    if (notBooleans_.count == 0) return ColumnType::Boolean;
    return notTimes_.count == 0 ? ColumnType::Time : ColumnType::Text;
}

std::optional<ImportNote> ColumnScan::note() const {
    const ColumnType found = type();
    ImportNote out;
    if (found == ColumnType::Real && tooLong_.count == notIntegers_.count) {
        out.kind = ImportNote::Kind::RoundedIntegers;
        out.type = found;
        out.count = tooLong_.count;
        out.lines = tooLong_.lines;
        out.example = tooLong_.example;
        return out;
    }
    if (found != ColumnType::Text || count_ == 0) return std::nullopt;
    // the type that the most values have (the narrower of two that have as many)
    const Misfits* fewest = &notIntegers_;
    out.type = ColumnType::Integer;
    if (notReals_.count < fewest->count) fewest = &notReals_, out.type = ColumnType::Real;
    if (notBooleans_.count < fewest->count) fewest = &notBooleans_, out.type = ColumnType::Boolean;
    if (notTimes_.count < fewest->count) fewest = &notTimes_, out.type = ColumnType::Time;
    if (fewest->count * 2 > count_) return std::nullopt;
    out.kind = ImportNote::Kind::MixedColumn;
    out.count = fewest->count;
    out.lines = fewest->lines;
    out.example = fewest->example;
    return out;
}

bool fits(std::string_view text, ColumnType type, char decimalMark) {
    std::int64_t integer;
    bool boolean, zone;
    switch (type) {
    case ColumnType::Integer:
    case ColumnType::Real: return isReal(text, decimalMark);
    case ColumnType::Boolean: return readBoolean(text, &boolean);
    case ColumnType::Time: return readTime(text, &integer, &zone);
    case ColumnType::Text: break;
    }
    return true;
}

bool isMissing(std::string_view text, const TextFormat& format) {
    text = trimmed(text);
    return text.empty() || std::find(format.missing.begin(), format.missing.end(), text) != format.missing.end();
}

std::vector<std::string> columnNames(const std::vector<std::string_view>& given, std::size_t count) {
    std::vector<std::string> names;
    std::set<std::string> taken;
    for (std::size_t i = 0; i < count; ++i) names.emplace_back(i < given.size() ? trimmed(given[i]) : std::string_view());
    const std::set<std::string> written(names.begin(), names.end());
    for (std::size_t i = 0; i < count; ++i) {
        const std::string base = names[i].empty() ? "column " + std::to_string(i + 1) : names[i];
        std::string name = base;
        // (a name made here is not one that another column has in the file)
        const auto free = [&] { return !taken.count(name) && (name == names[i] || !written.count(name)); };
        for (int k = 2; !free(); ++k) name = base + "_" + std::to_string(k);
        names[i] = name;
        taken.insert(name);
    }
    return names;
}

std::vector<std::string_view> namesInComment(std::string_view comment, const TextFormat& format) {
    std::vector<std::string_view> out;
    comment.remove_prefix(std::min(format.comment.size(), comment.size()));
    comment = trimmed(comment);
    // (without quotes: the fields are pieces of the comment, which outlives the reader)
    CsvReader(comment, format.delimiter, '\0').nextRow(&out);
    return out;
}

}  // namespace calculate_plot::tables

namespace calculate_plot {

TextPreview inspectText(std::string_view bytes, std::size_t skipLines) {
    using namespace tables;
    const support::CLocale numbersWithAPoint;
    TextPreview out;
    TextFormat& format = out.format;
    format.encoding = encodingOf(bytes);
    const bool cutShort = bytes.size() > kPreviewBytes;
    std::string storage;
    const std::string_view text = decoded(bytes.substr(0, kPreviewBytes), format.encoding, &storage);

    format.skipLines = skipLines;
    CsvReader lines(text, ',', '\0');
    lines.skipLines(skipLines);
    const std::size_t start = text.find_first_not_of(" \t\r\n", lines.position());
    if (start == std::string_view::npos) return out;
    if (text[start] == '#' || text[start] == '%') format.comment = text[start];
    format.delimiter = delimiterOf(text, format, cutShort);
    Sample sample = sampleRows(text, format, cutShort);
    std::vector<Row>& rows = sample.rows;
    if (rows.empty()) return out;
    format.decimalMark = decimalMarkOf(rows, format.delimiter);

    // The first row is the names if a field of it is not of its column's type, as the other rows have it
    const std::size_t columns = widest(rows);
    std::vector<bool> empty;
    const std::vector<ColumnType> below = typesOf(rows, 1, columns, format, &empty);
    bool isHeader = false, typedColumn = false, hasText = false;
    for (std::size_t c = 0; c < columns; ++c) {
        typedColumn = typedColumn || below[c] != ColumnType::Text;
        if (c >= rows[0].size() || isMissing(rows[0][c], format)) continue;
        isHeader = isHeader || !fits(rows[0][c], below[c], format.decimalMark);
        ColumnScan own(format.decimalMark);
        own.add(rows[0][c], 0);
        hasText = hasText || own.type() == ColumnType::Text;
    }
    const std::vector<std::string_view> commented = namesInComment(sample.firstComment, format);
    if (!isHeader && commented.size() == columns) {
        format.headerInComment = true;
        out.names = columnNames(commented, columns);
    } else if (isHeader || (!typedColumn && hasText)) {
        out.headerAssumed = !isHeader;
        out.names = columnNames({rows[0].begin(), rows[0].end()}, columns);
        rows.erase(rows.begin());
    } else {
        format.header = false;
        out.names = columnNames({}, columns);
    }
    if (rows.size() > kPreviewRows) rows.resize(kPreviewRows);
    out.types = typesOf(rows, 0, columns, format, &empty);
    out.rows = std::move(rows);
    return out;
}

TextPreview previewText(std::string_view bytes, const TextFormat& format) {
    using namespace tables;
    const support::CLocale numbersWithAPoint;
    TextPreview out;
    out.format = format;
    std::string storage;
    const std::string_view text = decoded(bytes.substr(0, kPreviewBytes), format.encoding, &storage);
    Sample sample = sampleRows(text, format, bytes.size() > kPreviewBytes);
    std::vector<Row>& rows = sample.rows;
    std::size_t columns = widest(rows);
    if (format.header && format.headerInComment) {
        const std::vector<std::string_view> given = namesInComment(sample.firstComment, format);
        columns = std::max(columns, given.size());
        out.names = columnNames(given, columns);
    } else if (format.header && !rows.empty()) {
        out.names = columnNames({rows[0].begin(), rows[0].end()}, columns);
        rows.erase(rows.begin());
    } else {
        out.names = columnNames({}, columns);
    }
    if (rows.size() > kPreviewRows) rows.resize(kPreviewRows);
    std::vector<bool> empty;
    out.types = typesOf(rows, 0, columns, format, &empty);
    out.rows = std::move(rows);
    return out;
}

namespace {

// False when it is not of the column's type, and then it is missing.
bool appendValue(Column* column, std::string_view text, const TextFormat& format) {
    std::int64_t integer = 0;
    double real = 0;
    bool boolean = false;
    const bool isText = column->type() == ColumnType::Text;
    if (isText ? tables::trimmed(text).empty() : tables::isMissing(text, format)) return column->appendMissing(), true;
    bool read = true;
    switch (column->type()) {
    case ColumnType::Integer: read = tables::readInteger(text, &integer) && column->appendInteger(integer); break;
    case ColumnType::Real: read = tables::readReal(text, format.decimalMark, &real) && column->appendReal(real); break;
    case ColumnType::Boolean: read = tables::readBoolean(text, &boolean) && column->appendBoolean(boolean); break;
    case ColumnType::Time: read = tables::readTime(text, &integer, &boolean) && column->appendTime(integer); break;
    case ColumnType::Text: column->appendText(text); break;
    }
    if (!read) column->appendMissing();
    return read;
}

void addLine(ImportNote* note, std::size_t line) {
    ++note->count;
    if (note->lines.size() < tables::kNoteLines) note->lines.push_back(line);
}

}  // namespace

// The text is gone through twice, first for the types and then for the values, so that the fields need not be kept.
std::optional<Table> readText(std::string_view bytes, const TextFormat& format, const ReadOptions& options, std::vector<ImportNote>* notes) {
    using namespace tables;
    using Kind = ImportNote::Kind;
    const support::CLocale numbersWithAPoint;
    std::string storage;
    const std::string_view text = decoded(bytes, format.encoding, &storage);
    const bool namesInRow = format.header && !format.headerInComment;

    // After every few thousand rows, how far one of the two passes is; false: stop
    const auto goesOn = [&](const CsvReader& reader, std::size_t* row, double pass) {
        if (!options.progress || ++*row % kProgressRows != 0) return true;
        return options.progress((pass + double(reader.position()) / double(text.size())) / 2);
    };
    const auto choice = [&](std::size_t c) { return c < options.columns.size() ? options.columns[c] : ReadOptions::ColumnChoice(); };

    std::vector<ColumnScan> scans;
    std::vector<std::string> given;  // the names in the file
    std::vector<std::string_view> fields;
    CsvReader first = readerOf(text, format);
    std::size_t row = 0;
    for (bool atStart = true; first.nextRow(&fields);) {
        if (!goesOn(first, &row, 0)) return std::nullopt;
        if (fields.empty()) continue;
        if (atStart && format.header) {
            const auto names = namesInRow ? fields : namesInComment(first.commentBefore(), format);
            given.assign(names.begin(), names.end());
        }
        const bool isNames = atStart && namesInRow;
        atStart = false;
        while (scans.size() < std::max(fields.size(), given.size())) scans.emplace_back(format.decimalMark);
        if (isNames) continue;
        for (std::size_t c = 0; c < fields.size(); ++c)
            if (!choice(c).type && !choice(c).skip && !isMissing(fields[c], format)) scans[c].add(fields[c], first.line());
    }

    const std::vector<std::string> names = columnNames({given.begin(), given.end()}, scans.size());
    std::vector<Column> columns;
    for (std::size_t c = 0; c < scans.size(); ++c) {
        columns.emplace_back(choice(c).type.value_or(scans[c].type()));
        if (auto note = scans[c].note()) {
            note->column = names[c];
            notes->push_back(std::move(*note));
        }
    }

    const std::size_t expected = given.empty() ? scans.size() : given.size();
    ImportNote shortRows, longRows;
    shortRows.kind = Kind::ShortRows, longRows.kind = Kind::LongRows;
    std::vector<ImportNote> unread(columns.size());
    CsvReader second = readerOf(text, format);
    row = 0;
    for (bool skip = namesInRow; second.nextRow(&fields);) {
        if (!goesOn(second, &row, 1)) return std::nullopt;
        if (fields.empty()) continue;
        if (skip) {
            skip = false;
            continue;
        }
        if (fields.size() < expected) addLine(&shortRows, second.line());
        if (fields.size() > expected) addLine(&longRows, second.line());
        for (std::size_t c = 0; c < columns.size(); ++c) {
            if (choice(c).skip) continue;
            if (c >= fields.size()) {
                columns[c].appendMissing();
            } else if (!appendValue(&columns[c], fields[c], format)) {
                if (unread[c].count == 0) unread[c].example = exampleOf(trimmed(fields[c]));
                addLine(&unread[c], second.line());
            }
        }
    }
    for (std::size_t c = 0; c < columns.size(); ++c) {
        if (unread[c].count == 0) continue;
        unread[c].kind = Kind::Unread, unread[c].column = names[c], unread[c].type = columns[c].type();
        notes->push_back(std::move(unread[c]));
    }
    if (shortRows.count > 0) notes->push_back(std::move(shortRows));
    if (longRows.count > 0) notes->push_back(std::move(longRows));
    if (second.unclosedQuoteLine() > 0) {
        ImportNote note;
        note.kind = Kind::UnclosedQuote;
        addLine(&note, second.unclosedQuoteLine());
        notes->push_back(std::move(note));
    }

    Table out;
    std::string error;  // (the names are unique and the lengths equal: no column is refused)
    for (std::size_t c = 0; c < columns.size(); ++c)
        if (!choice(c).skip) out.addColumn(names[c], std::move(columns[c]), &error);
    return out;
}

Table readText(std::string_view bytes, const TextFormat& format, std::vector<ImportNote>* notes) { return *readText(bytes, format, ReadOptions(), notes); }

}  // namespace calculate_plot
