// The statistics of a table's columns, against NumPy 2.5.3 (tests/oracle/statistics.json, written by
// tools/oracle/make_statistics_oracle.py).
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <vector>

using namespace calculate_plot;
using support::Json;

namespace {

const Json& oracle() {
    static const Json o = [] {
        std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/statistics.json", std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        return *support::parseJson(text.str(), nullptr);
    }();
    return o;
}

void compare(const Statistics& got, const Json& want, const std::string& what) {
    const auto check = [&](const char* name, const std::optional<double>& value) {
        const Json* w = want.find(name);
        ASSERT_EQ(value.has_value(), w != nullptr) << what << ": " << name;
        if (!w) return;
        const double expected = std::strtod(w->asString().c_str(), nullptr);
        // (the shape takes powers of the C library)
        const bool exact = testing_support::kReferenceLibm || (std::string(name) != "skewness" && std::string(name) != "excessKurtosis");
        EXPECT_TRUE((std::isnan(*value) && std::isnan(expected)) || testing_support::sameNumber(*value, expected, exact))
            << what << ": " << name << " " << *value << " instead of " << expected;
    };
    check("sum", got.sum);
    check("mean", got.mean);
    check("sampleDeviation", got.sampleDeviation);
    check("populationDeviation", got.populationDeviation);
    check("lowerQuartile", got.lowerQuartile);
    check("median", got.median);
    check("upperQuartile", got.upperQuartile);
    check("skewness", got.skewness);
    check("excessKurtosis", got.excessKurtosis);
}

}  // namespace

TEST(Statistics, AreNumpys) {
    int index = 0;
    for (const Json& c : oracle().find("columns")->items()) {
        const std::string type = c.find("type")->asString(), what = type + " column " + std::to_string(index++);
        Column column(type == "real" ? ColumnType::Real : type == "integer" ? ColumnType::Integer : ColumnType::Boolean);
        std::size_t missing = 0, notNumbers = 0;
        for (const Json& v : c.find("rows")->items()) {
            if (v.type() == Json::Type::Null) column.appendMissing(), ++missing;
            else if (type == "integer") column.appendInteger(std::int64_t(v.asNumber()));
            else if (type == "boolean") column.appendBoolean(v.asNumber() != 0);
            else column.appendReal(std::strtod(v.asString().c_str(), nullptr)), notNumbers += v.asString() == "nan";
        }
        const auto got = columnStatistics(column, nullptr);
        ASSERT_TRUE(got);
        EXPECT_EQ(got->missing, missing) << what;
        EXPECT_EQ(got->notNumbers, notNumbers) << what;
        EXPECT_EQ(got->count + missing + notNumbers, column.size()) << what;
        compare(*got, *c.find("statistics"), what);
    }
    EXPECT_GT(index, 20);
}

// Whole numbers are added in blocks once they are many, and reals by halves
TEST(Statistics, OfManyRows) {
    Column whole(ColumnType::Integer), real(ColumnType::Real);
    for (std::int64_t i = 0; i < 30000; ++i) {
        whole.appendInteger(i * 7919 % 10007);
        real.appendReal(double(i * 7919 % 10007) * 0.1);
    }
    const auto w = columnStatistics(whole, nullptr), r = columnStatistics(real, nullptr);
    compare(*w, *oracle().find("long")->find("integer"), "whole");
    compare(*r, *oracle().find("long")->find("real"), "real");
    EXPECT_EQ(w->distinct, 10000u);
    EXPECT_TRUE(w->moreDistinct);  // (there are 10 007)
    EXPECT_EQ(w->integerSum, 30000 / 10007 * (10007LL * 10006 / 2) + [] {
        std::int64_t rest = 0;
        for (std::int64_t i = 30000 / 10007 * 10007; i < 30000; ++i) rest += i * 7919 % 10007;
        return rest;
    }());
}

TEST(Statistics, ExtremesAndDistinctValuesOfEveryType) {
    Column n(ColumnType::Integer), t(ColumnType::Time), s(ColumnType::Text), b(ColumnType::Boolean), x(ColumnType::Real);
    for (const std::int64_t v : {std::int64_t(5), std::numeric_limits<std::int64_t>::max(), std::numeric_limits<std::int64_t>::max() - 1, std::int64_t(5)}) n.appendInteger(v);
    const auto ofN = columnStatistics(n, nullptr);
    EXPECT_EQ(ofN->minimumRow, 0u);
    EXPECT_EQ(ofN->maximumRow, 1u);  // told apart, though equal as float64
    EXPECT_EQ(ofN->distinct, 3u);
    EXPECT_FALSE(ofN->moreDistinct);
    EXPECT_FALSE(ofN->integerSum);  // it does not fit

    t.appendMissing();
    for (const int v : {30, 20, 20}) t.appendTime(v);
    const auto ofT = columnStatistics(t, nullptr);
    EXPECT_EQ(ofT->minimumRow, 2u);
    EXPECT_EQ(ofT->maximumRow, 1u);
    EXPECT_EQ(ofT->distinct, 2u);
    EXPECT_EQ(ofT->missing, 1u);
    EXPECT_FALSE(ofT->mean);

    for (const char* v : {"b", "", "a", "b"}) s.appendText(v);
    const auto ofS = columnStatistics(s, nullptr);
    EXPECT_EQ(ofS->count, 4u);
    EXPECT_EQ(ofS->distinct, 3u);
    EXPECT_EQ(ofS->minimumRow, 1u);
    EXPECT_EQ(ofS->maximumRow, 0u);
    EXPECT_FALSE(ofS->sum);

    for (const bool v : {true, false, true}) b.appendBoolean(v);
    const auto ofB = columnStatistics(b, nullptr);
    EXPECT_EQ(ofB->integerSum, 2);
    EXPECT_EQ(ofB->distinct, 2u);
    EXPECT_FALSE(ofB->median);

    for (const double v : {0.0, -0.0, std::nan(""), 1.0}) x.appendReal(v);
    const auto ofX = columnStatistics(x, nullptr);
    EXPECT_EQ(ofX->distinct, 2u);
    EXPECT_EQ(ofX->notNumbers, 1u);
    EXPECT_EQ(ofX->maximumRow, 3u);
}

TEST(Statistics, OfASubset) {
    Column x(ColumnType::Real);
    for (const double v : {1.0, 2.0, 30.0, 4.0}) x.appendReal(v);
    x.appendMissing();
    const std::vector<bool> some{false, true, false, true, true}, none(5, false);
    const auto got = columnStatistics(x, &some);
    ASSERT_TRUE(got);
    EXPECT_EQ(got->count, 2u);
    EXPECT_EQ(got->missing, 1u);
    EXPECT_EQ(got->mean, 3.0);
    EXPECT_EQ(got->minimumRow, 1u);
    EXPECT_EQ(got->maximumRow, 3u);
    const auto empty = columnStatistics(x, &none);
    ASSERT_TRUE(empty);
    EXPECT_EQ(empty->count, 0u);
    EXPECT_FALSE(empty->mean);
    EXPECT_FALSE(empty->minimumRow);
    const std::vector<bool> wrong(3, true);
    EXPECT_FALSE(columnStatistics(x, &wrong));
}
