// A column's values as text, and in another type.
#include "calculate-plot/tables.hpp"
#include "support/c_locale.hpp"
#include "support/pyformat.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot {

std::string valueText(const Column& column, std::size_t row) {
    if (column.missing(row)) return std::string();
    const support::CLocale numbersWithPoints;
    switch (column.type()) {
    case ColumnType::Integer: return std::to_string(column.integer(row));
    case ColumnType::Real: return support::pythonRepr(column.real(row));
    case ColumnType::Boolean: return column.boolean(row) ? "True" : "False";
    case ColumnType::Time: return tables::writtenTime(column.time(row));
    case ColumnType::Text: break;
    }
    return std::string(column.text(row));
}

bool canConvert(ColumnType from, ColumnType to) { return from == to || from == ColumnType::Text || to == ColumnType::Text || (from != ColumnType::Time && to != ColumnType::Time); }

namespace {

constexpr double kTwoTo63 = 9223372036854775808.0;

bool appendFromText(std::string_view text, Column* out) {
    static const std::vector<std::string> kMissing = TextFormat().missing;
    text = tables::trimmed(text);
    if (text.empty() || std::find(kMissing.begin(), kMissing.end(), text) != kMissing.end()) return out->appendMissing(), true;
    std::int64_t integer = 0;
    double real = 0;
    bool boolean = false;
    switch (out->type()) {
    case ColumnType::Integer: return tables::readInteger(text, &integer) && out->appendInteger(integer);
    case ColumnType::Real: return tables::readReal(text, '.', &real) && out->appendReal(real);
    case ColumnType::Boolean: return tables::readBoolean(text, &boolean) && out->appendBoolean(boolean);
    default: return tables::readTime(text, &integer, &boolean) && out->appendTime(integer);
    }
}

bool appendInteger(std::int64_t v, Column* out, std::size_t* rounded) {
    if (out->type() == ColumnType::Boolean) return (v == 0 || v == 1) && out->appendBoolean(v == 1);
    const double real = double(v);
    if (real == kTwoTo63 || std::int64_t(real) != v) ++*rounded;
    return out->appendReal(real);
}

bool appendReal(double v, Column* out) {
    if (out->type() == ColumnType::Boolean) return (v == 0 || v == 1) && out->appendBoolean(v == 1);
    return v >= -kTwoTo63 && v < kTwoTo63 && std::trunc(v) == v && out->appendInteger(std::int64_t(v));
}

}  // namespace

std::optional<Column> convertColumn(const Column& column, ColumnType type, Unconverted* left) {
    const support::CLocale numbersWithPoints;
    *left = {};
    if (!canConvert(column.type(), type)) return std::nullopt;
    if (column.type() == type) return column;
    Column out(type);
    out.unit = column.unit;
    out.description = column.description;
    for (std::size_t row = 0; row < column.size(); ++row) {
        if (column.missing(row)) {
            out.appendMissing();
            continue;
        }
        bool fits = false;
        if (type == ColumnType::Text) fits = out.appendText(valueText(column, row));
        else if (column.type() == ColumnType::Text) fits = appendFromText(column.text(row), &out);
        else if (column.type() == ColumnType::Integer) fits = appendInteger(column.integer(row), &out, &left->rounded);
        else if (column.type() == ColumnType::Real) fits = appendReal(column.real(row), &out);
        else fits = type == ColumnType::Integer ? out.appendInteger(column.boolean(row)) : out.appendReal(column.boolean(row));
        if (fits) continue;
        out.appendMissing();
        if (left->count++ == 0) left->example = valueText(column, row).substr(0, 200);
        if (left->rows.size() < 10) left->rows.push_back(row);
    }
    return out;
}

}  // namespace calculate_plot
