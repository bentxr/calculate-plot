#include "calculate-plot/tables.hpp"

#include <algorithm>
#include <limits>
#include <utility>

namespace calculate_plot {

// Counts a row whose value has just been stored, and whether it has one
void Column::addRow(bool valid) {
    if (!valid && missingCount_ == 0) valid_.assign(size_ / 64 + 1, ~std::uint64_t(0));  // the first missing: all before it are there
    if (!valid || missingCount_ > 0) {
        if (size_ / 64 >= valid_.size()) valid_.push_back(~std::uint64_t(0));
        if (!valid) valid_[size_ / 64] &= ~(std::uint64_t(1) << (size_ % 64)), ++missingCount_;
    }
    ++size_;
}

bool Column::appendInteger(std::int64_t value) {
    if (type_ != ColumnType::Integer) return false;
    integers_.push_back(value);
    addRow(true);
    return true;
}

bool Column::appendReal(double value) {
    if (type_ != ColumnType::Real) return false;
    reals_.push_back(value);
    addRow(true);
    return true;
}

bool Column::appendBoolean(bool value) {
    if (type_ != ColumnType::Boolean) return false;
    booleans_.push_back(value);
    addRow(true);
    return true;
}

bool Column::appendText(std::string_view value) {
    if (type_ != ColumnType::Text) return false;
    bytes_.append(value);
    ends_.push_back(bytes_.size());
    addRow(true);
    return true;
}

bool Column::appendTime(std::int64_t nanoseconds) {
    if (type_ != ColumnType::Time) return false;
    integers_.push_back(nanoseconds);
    addRow(true);
    return true;
}

void Column::appendMissing() {
    switch (type_) {
    case ColumnType::Integer:
    case ColumnType::Time: integers_.push_back(0); break;
    case ColumnType::Real: reals_.push_back(std::numeric_limits<double>::quiet_NaN()); break;
    case ColumnType::Boolean: booleans_.push_back(0); break;
    case ColumnType::Text: ends_.push_back(bytes_.size()); break;
    }
    addRow(false);
}

std::string_view Column::text(std::size_t row) const {
    const std::size_t begin = row == 0 ? 0 : ends_[row - 1];
    return std::string_view(bytes_).substr(begin, ends_[row] - begin);
}

// Adds a row of a column of the same type
void Column::appendFrom(const Column& other, std::size_t row) {
    if (other.missing(row)) return appendMissing();
    switch (type_) {
    case ColumnType::Integer: appendInteger(other.integer(row)); break;
    case ColumnType::Real: appendReal(other.real(row)); break;
    case ColumnType::Boolean: appendBoolean(other.boolean(row)); break;
    case ColumnType::Text: appendText(other.text(row)); break;
    case ColumnType::Time: appendTime(other.time(row)); break;
    }
}

std::optional<Column> Column::slice(const std::vector<bool>& mask) const {
    if (mask.size() != size_) return std::nullopt;
    Column out(type_);
    out.unit = unit;
    out.description = description;
    for (std::size_t row = 0; row < size_; ++row)
        if (mask[row]) out.appendFrom(*this, row);
    return out;
}

Column Column::head(std::size_t rows) const {
    Column out(type_);
    out.unit = unit;
    out.description = description;
    for (std::size_t row = 0; row < std::min(rows, size_); ++row) out.appendFrom(*this, row);
    return out;
}

std::vector<std::string> Table::columnNames() const {
    std::vector<std::string> names;
    for (const Named& c : columns_) names.push_back(c.name);
    return names;
}

bool Table::addColumn(const std::string& columnName, Column added, std::string* error) {
    if (columnName.empty()) return *error = "a column needs a name", false;
    if (column(columnName)) return *error = "the table already has a column '" + columnName + "'", false;
    if (subset(columnName)) return *error = "the table already has a subset '" + columnName + "'", false;
    if (!columns_.empty() && added.size() != rows())
        return *error = "column '" + columnName + "' has " + std::to_string(added.size()) + " rows, the table has " + std::to_string(rows()), false;
    columns_.push_back({columnName, std::make_shared<const Column>(std::move(added)), {}});
    return true;
}

std::size_t Table::indexOf(std::string_view columnName) const {
    std::size_t i = 0;
    while (i < columns_.size() && columns_[i].name != columnName) ++i;
    return i;
}

const Column* Table::column(std::string_view columnName) const {
    const std::size_t i = indexOf(columnName);
    return i == columns_.size() ? nullptr : columns_[i].column.get();
}

bool Table::describeColumn(std::string_view columnName, const std::string& unit, const std::string& description) {
    const std::size_t i = indexOf(columnName);
    if (i == columns_.size()) return false;
    Column described = *columns_[i].column;
    described.unit = unit;
    described.description = description;
    columns_[i].column = std::make_shared<const Column>(std::move(described));
    return true;
}

std::optional<Table> Table::slice(const std::vector<bool>& mask) const {
    if (mask.size() != rows()) return std::nullopt;
    Table out;
    out.name = name;
    out.parameters = parameters;
    for (const Named& c : columns_) out.columns_.push_back({c.name, std::make_shared<const Column>(*c.column->slice(mask)), {}});
    return out;
}

Table Table::head(std::size_t rows) const {
    Table out;
    out.name = name;
    out.parameters = parameters;
    for (const Named& c : columns_) out.columns_.push_back({c.name, std::make_shared<const Column>(c.column->head(rows)), {}});
    return out;
}

}  // namespace calculate_plot
