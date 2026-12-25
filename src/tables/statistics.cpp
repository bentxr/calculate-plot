#include "calculate-plot/tables.hpp"
#include "support/histogram.hpp"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <unordered_set>
#include <utility>

namespace calculate_plot {

namespace {

constexpr std::size_t kMostDistinct = 10000;

// How many different values there are, counted until there are too many
template <typename T, typename ValueAt> void countDistinct(const std::vector<std::size_t>& rows, ValueAt valueAt, Statistics* out) {
    std::unordered_set<T> seen;
    for (const std::size_t row : rows) {
        seen.insert(valueAt(row));
        if (seen.size() > kMostDistinct) break;
    }
    out->moreDistinct = seen.size() > kMostDistinct;
    out->distinct = std::min(seen.size(), kMostDistinct);
}

// The rows of the first smallest and the first largest value
template <typename ValueAt> void findExtremes(const std::vector<std::size_t>& rows, ValueAt valueAt, Statistics* out) {
    if (rows.empty()) return;
    const auto less = [&](std::size_t a, std::size_t b) { return valueAt(a) < valueAt(b); };
    out->minimumRow = *std::min_element(rows.begin(), rows.end(), less);
    out->maximumRow = *std::max_element(rows.begin(), rows.end(), less);
}

// np.mean of (x - mean) ** power
double centralMoment(const std::vector<double>& x, double mean, int power) {
    std::vector<double> d;
    d.reserve(x.size());
    for (const double v : x) d.push_back(power == 2 ? (v - mean) * (v - mean) : std::pow(v - mean, power));
    return support::npMean(d);
}

// The statistics of numbers; `integer`: they were whole ones, which NumPy adds in blocks
void describeNumbers(std::vector<double> x, bool integer, Statistics* out) {
    out->mean = support::npMean(x, integer);
    out->populationDeviation = support::npStd(x, integer);
    if (x.size() > 1) out->sampleDeviation = support::npStd(x, integer, 1);
    const double m2 = centralMoment(x, *out->mean, 2);
    const double m3 = centralMoment(x, *out->mean, 3), m4 = centralMoment(x, *out->mean, 4);
    std::sort(x.begin(), x.end());  // (the three below sort a copy, which is quick when it is sorted)
    if (m2 > 0 && x.front() < x.back()) {
        out->skewness = m3 / std::pow(m2, 1.5);
        out->excessKurtosis = m4 / (m2 * m2) - 3;
    }
    out->lowerQuartile = support::npPercentile(x, 25);
    out->median = support::npMedian(x, integer);
    out->upperQuartile = support::npPercentile(x, 75);
}

}  // namespace

std::optional<Statistics> columnStatistics(const Column& column, const std::vector<bool>* subset) {
    if (subset && subset->size() != column.size()) return std::nullopt;
    Statistics out;
    std::vector<std::size_t> rows;  // those with a value
    for (std::size_t row = 0; row < column.size(); ++row) {
        if (subset && !(*subset)[row]) continue;
        if (column.missing(row)) ++out.missing;
        else if (column.type() == ColumnType::Real && std::isnan(column.real(row))) ++out.notNumbers;
        else rows.push_back(row);
    }
    out.count = rows.size();
    // the values as NumPy adds them
    std::vector<double> x;
    std::int64_t sum = 0;
    bool fits = true;
    switch (column.type()) {
    case ColumnType::Text: {
        const auto at = [&](std::size_t row) { return column.text(row); };
        countDistinct<std::string_view>(rows, at, &out);
        findExtremes(rows, at, &out);
        return out;
    }
    case ColumnType::Real: {
        const auto at = [&](std::size_t row) { return column.real(row); };
        countDistinct<double>(rows, at, &out);
        findExtremes(rows, at, &out);
        for (const std::size_t row : rows) x.push_back(column.real(row));
        break;
    }
    default: {
        const bool condition = column.type() == ColumnType::Boolean;
        const auto at = [&](std::size_t row) { return condition ? std::int64_t(column.boolean(row)) : column.integer(row); };
        countDistinct<std::int64_t>(rows, at, &out);
        findExtremes(rows, at, &out);
        if (column.type() == ColumnType::Time) return out;
        for (const std::size_t row : rows) {
            x.push_back(double(at(row)));
            fits = fits && !__builtin_add_overflow(sum, at(row), &sum);
        }
    }
    }
    if (rows.empty()) return out;
    const bool integer = column.type() != ColumnType::Real;
    if (integer && fits) out.integerSum = sum;
    out.sum = support::npSum(x, integer);
    if (column.type() == ColumnType::Boolean) out.mean = support::npMean(x, integer);
    else describeNumbers(std::move(x), integer, &out);
    return out;
}

}  // namespace calculate_plot
