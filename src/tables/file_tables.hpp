#pragma once
// The kinds of files that hold tables of their own, one behind the functions of tables.hpp, and what they share.

#include "calculate-plot/tables.hpp"

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace calculate_plot::tables {

// tablesIn and readTableIn for each kind. The calling thread must be in the C locale.
std::optional<std::vector<TableInFile>> tablesInWorkbook(std::string_view bytes, std::size_t sampleRows, std::optional<bool> header, std::string* error);
std::optional<Table> readSheet(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);
std::optional<std::vector<TableInFile>> tablesInFits(std::string_view bytes, std::size_t sampleRows, std::string* error);
std::optional<Table> readFitsTable(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);

bool isVotable(std::string_view bytes);  // by how it begins
std::optional<std::vector<TableInFile>> tablesInVotable(std::string_view bytes, std::size_t sampleRows, std::string* error);
std::optional<Table> readVotable(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);

std::optional<std::vector<TableInFile>> tablesInParquet(std::string_view bytes, std::size_t sampleRows, std::string* error);
std::optional<Table> readParquet(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);

std::optional<std::vector<TableInFile>> tablesInArrow(std::string_view bytes, std::size_t sampleRows, std::string* error);
std::optional<Table> readArrow(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);
// The units and descriptions of the columns that a schema of Arrow, in base64, tells
void describeByArrow(std::string_view schema, Table* table);

// The table of a FITS file in the extension of that number (from 1; 0: the first table), at most `most` rows of the *rows that it has
std::optional<Table> readFitsExtension(std::string_view bytes, std::size_t number, std::size_t most, const ReadOptions& options, std::vector<ImportNote>* notes, std::size_t* rows, std::string* error);

// Text that should be ASCII: what is not is read as other files' texts are
std::string textOf(std::string_view bytes);

// The column in the type that the caller wants, when there is a rule for it. *note is then about the values that are not of it;
// `line` gives a row's number in the file.
void chooseType(Column* column, ColumnType type, const std::function<std::size_t(std::size_t row)>& line, ImportNote* note);

}  // namespace calculate_plot::tables
