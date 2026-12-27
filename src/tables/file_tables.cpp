#include "tables/file_tables.hpp"

#include "support/c_locale.hpp"
#include "tables/text_file.hpp"
#include "tables/zip.hpp"

#include <algorithm>

namespace calculate_plot {

namespace {

constexpr std::size_t kSampleRows = 200;
constexpr std::size_t kNoteRows = 10;

enum class Kind { None, Workbook, Fits, Votable, Parquet, Arrow };

Kind kindOf(std::string_view bytes) {
    if (bytes.substr(0, 9) == "SIMPLE  =") return Kind::Fits;
    if (bytes.substr(0, 4) == "PAR1") return Kind::Parquet;
    if (bytes.substr(0, 6) == "ARROW1" || bytes.substr(0, 4) == "FEA1") return Kind::Arrow;
    if (tables::isVotable(bytes)) return Kind::Votable;
    if (bytes.substr(0, 4) == "\xD0\xCF\x11\xE0") return Kind::Workbook;  // (to say why it is refused)
    tables::ZipReader archive;
    std::string none;
    std::uint64_t size = 0;
    return bytes.substr(0, 4) == "PK\x03\x04" && archive.open(bytes, &none) && archive.size("[Content_Types].xml", &size) ? Kind::Workbook : Kind::None;
}

const char* const kNone = "this is not a file with tables that can be read";

}  // namespace

std::string tables::textOf(std::string_view bytes) {
    if (isUtf8(bytes)) return std::string(bytes);
    std::string storage;
    return std::string(decoded(bytes, TextFormat::Encoding::Windows1252, &storage));
}

void tables::chooseType(Column* column, ColumnType type, const std::function<std::size_t(std::size_t row)>& line, ImportNote* note) {
    if (column->type() == type) return;
    Unconverted left;
    auto converted = convertColumn(*column, type, &left);
    if (!converted) return;
    *column = std::move(*converted);
    if (note->kind != ImportNote::Kind::Unread) note->count = 0, note->lines.clear();
    if (left.count == 0) return;
    if (note->count == 0) note->example = left.example;
    note->kind = ImportNote::Kind::Unread, note->type = type, note->count += left.count;
    for (const std::size_t row : left.rows) note->lines.push_back(line(row));
    std::sort(note->lines.begin(), note->lines.end());
    note->lines.resize(std::min(note->lines.size(), kNoteRows));
}

bool holdsTables(std::string_view bytes) { return kindOf(bytes) != Kind::None; }

std::optional<std::vector<TableInFile>> tablesIn(std::string_view bytes, const ReadOptions& options, std::string* error) {
    const support::CLocale numbersWithAPoint;
    switch (kindOf(bytes)) {
    case Kind::Workbook: return tables::tablesInWorkbook(bytes, kSampleRows, options.header, error);
    case Kind::Fits: return tables::tablesInFits(bytes, kSampleRows, error);
    case Kind::Votable: return tables::tablesInVotable(bytes, kSampleRows, error);
    case Kind::Parquet: return tables::tablesInParquet(bytes, kSampleRows, error);
    case Kind::Arrow: return tables::tablesInArrow(bytes, kSampleRows, error);
    case Kind::None: break;
    }
    return *error = kNone, std::nullopt;
}

std::optional<Table> readTableIn(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error) {
    const support::CLocale numbersWithAPoint;
    switch (kindOf(bytes)) {
    case Kind::Workbook: return tables::readSheet(bytes, which, options, notes, error);
    case Kind::Fits: return tables::readFitsTable(bytes, which, options, notes, error);
    case Kind::Votable: return tables::readVotable(bytes, which, options, notes, error);
    case Kind::Parquet: return tables::readParquet(bytes, which, options, notes, error);
    case Kind::Arrow: return tables::readArrow(bytes, which, options, notes, error);
    case Kind::None: break;
    }
    return *error = kNone, std::nullopt;
}

}  // namespace calculate_plot
