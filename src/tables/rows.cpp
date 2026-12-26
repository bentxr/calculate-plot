// The rows of a table: their order by a column, and one value changed.
#include "calculate-plot/tables.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot {

namespace {

template <typename Value> void sortBy(std::vector<std::size_t>::iterator begin, std::vector<std::size_t>::iterator end, bool descending, const Value& value) {
    std::stable_sort(begin, end, [&](std::size_t a, std::size_t b) { return descending ? value(b) < value(a) : value(a) < value(b); });
}

}  // namespace

std::vector<std::size_t> rowOrder(const Column& c, bool descending) {
    std::vector<std::size_t> rows(c.size());
    for (std::size_t row = 0; row < rows.size(); ++row) rows[row] = row;
    auto end = std::stable_partition(rows.begin(), rows.end(), [&](std::size_t row) { return !c.missing(row); });
    if (c.type() == ColumnType::Real) end = std::stable_partition(rows.begin(), end, [&](std::size_t row) { return !std::isnan(c.real(row)); });
    switch (c.type()) {
    case ColumnType::Integer:
    case ColumnType::Time: sortBy(rows.begin(), end, descending, [&](std::size_t row) { return c.integer(row); }); break;
    case ColumnType::Real: sortBy(rows.begin(), end, descending, [&](std::size_t row) { return c.real(row); }); break;
    case ColumnType::Boolean: sortBy(rows.begin(), end, descending, [&](std::size_t row) { return c.boolean(row); }); break;
    case ColumnType::Text: sortBy(rows.begin(), end, descending, [&](std::size_t row) { return c.text(row); }); break;
    }
    return rows;
}

std::optional<Column> withValue(const Column& column, std::size_t row, std::string_view text) {
    if (row >= column.size()) return std::nullopt;
    Column one(ColumnType::Text);
    if (text.empty()) one.appendMissing();
    else one.appendText(text);
    if (column.type() != ColumnType::Text) {
        Unconverted left;
        one = *convertColumn(one, column.type(), &left);
        if (left.count > 0) return std::nullopt;
    }
    Column out = column;
    const bool was = !column.missing(row), is = !one.missing(0);
    switch (column.type()) {
    case ColumnType::Integer:
    case ColumnType::Time: out.integers_[row] = one.integers_[0]; break;
    case ColumnType::Real: out.reals_[row] = one.reals_[0]; break;
    case ColumnType::Boolean: out.booleans_[row] = one.booleans_[0]; break;
    case ColumnType::Text: {
        const std::size_t begin = row == 0 ? 0 : out.ends_[row - 1], before = out.ends_[row] - begin;
        out.bytes_.replace(begin, before, one.bytes_);
        for (std::size_t i = row; i < out.size_; ++i) out.ends_[i] = out.ends_[i] - before + one.bytes_.size();
        break;
    }
    }
    if (was == is) return out;
    if (is) {
        out.valid_[row / 64] |= std::uint64_t(1) << (row % 64);
        if (--out.missingCount_ == 0) out.valid_.clear();  // (none is kept while no row is missing)
        return out;
    }
    if (out.missingCount_++ == 0) out.valid_.assign((out.size_ + 63) / 64, ~std::uint64_t(0));
    out.valid_[row / 64] &= ~(std::uint64_t(1) << (row % 64));
    return out;
}

}  // namespace calculate_plot
