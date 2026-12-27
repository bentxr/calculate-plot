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

// The column in the type that the caller wants, when there is a rule for it. *note is then about the values that are not of it;
// `line` gives a row's number in the file.
void chooseType(Column* column, ColumnType type, const std::function<std::size_t(std::size_t row)>& line, ImportNote* note);

}  // namespace calculate_plot::tables
