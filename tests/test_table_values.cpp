// The values of table cells read from text: numbers as Python's float() and int(), times as numpy.datetime64
// (tests/oracle/table_values.json, written by tools/oracle/make_table_values_oracle.py).
#include "support/json.hpp"
#include "tables/values.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

using namespace calculate_plot::tables;

namespace {

const calculate_plot::support::Json& oracle() {
    static const auto parsed = [] {
        std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/table_values.json", std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        return calculate_plot::support::parseJson(text.str(), nullptr);
    }();
    return *parsed;
}

// The bits of a double in hexadecimal, "nan" for any NaN
std::string bits(double x) {
    if (std::isnan(x)) return "nan";
    std::uint64_t b;
    std::memcpy(&b, &x, sizeof b);
    char text[17];
    std::snprintf(text, sizeof text, "%016llx", static_cast<unsigned long long>(b));
    return text;
}

}  // namespace

TEST(TableValues, NumbersReadAsPythonReadsThem) {
    const auto& cases = oracle().find("numbers")->items();
    ASSERT_GT(cases.size(), 100000u);
    for (const auto& c : cases) {
        const std::string text = c[0].asString();
        double real = 0;
        std::int64_t integer = 0;
        ASSERT_EQ(readReal(text, '.', &real) ? bits(real) : "no", c[1].isNull() ? "no" : c[1].asString()) << testing::PrintToString(text);
        ASSERT_EQ(isReal(text, '.'), !c[1].isNull()) << testing::PrintToString(text);
        ASSERT_EQ(readInteger(text, &integer) ? std::to_string(integer) : "no", c[2].isNull() ? "no" : c[2].asString()) << testing::PrintToString(text);
    }
}

TEST(TableValues, TimesReadAsNumpyReadsThem) {
    const auto& cases = oracle().find("times")->items();
    ASSERT_GT(cases.size(), 5000u);
    for (const auto& c : cases) {
        const std::string text = c[0].asString();
        std::int64_t ns = 0;
        bool zone = false;
        ASSERT_EQ(readTime(text, &ns, &zone) ? std::to_string(ns) : "no", c[1].isNull() ? "no" : c[1].asString()) << text;
    }
}

TEST(TableValues, ATimeSaysWhetherItHasAZone) {
    std::int64_t ns = 0;
    bool zone = false;
    EXPECT_TRUE(readTime("2026-12-25T10:00Z", &ns, &zone) && zone);
    EXPECT_TRUE(readTime("2026-12-25T10:00+00:00", &ns, &zone) && zone);
    EXPECT_TRUE(readTime("2026-12-25T10:00", &ns, &zone) && !zone);
    EXPECT_TRUE(readTime(" 2026-12-25 ", &ns, &zone) && !zone);  // (spaces around a cell's value do not count)
    // the ends of what nanoseconds can hold
    EXPECT_TRUE(readTime("2262-04-11T23:47:16.854775807", &ns, &zone));
    EXPECT_EQ(ns, INT64_MAX);
    EXPECT_FALSE(readTime("2262-04-11T23:47:16.854775808", &ns, &zone));
    EXPECT_TRUE(readTime("1677-09-21T00:12:43.145224193", &ns, &zone));
    EXPECT_EQ(ns, -INT64_MAX);
    EXPECT_FALSE(readTime("1677-09-21T00:12:43.145224192", &ns, &zone));  // (NumPy's "not a time")
}

TEST(TableValues, ADecimalCommaTakesThePlaceOfThePoint) {
    double x = 0;
    EXPECT_TRUE(readReal("-1,5e3", ',', &x));
    EXPECT_EQ(x, -1500);
    EXPECT_TRUE(readReal(",5", ',', &x));
    EXPECT_EQ(x, .5);
    EXPECT_TRUE(readReal("12", ',', &x));
    EXPECT_FALSE(readReal("1.5", ',', &x));
    EXPECT_FALSE(readReal("1.000,5", ',', &x));
}

TEST(TableValues, BooleansAreTrueAndFalseInAnyCase) {
    bool b = false;
    for (const char* text : {"true", "True", "TRUE", " true "}) EXPECT_TRUE(readBoolean(text, &b) && b) << text;
    for (const char* text : {"false", "False", "FALSE"}) EXPECT_TRUE(readBoolean(text, &b) && !b) << text;
    for (const char* text : {"", "t", "F", "yes", "0", "1", "truer", "tru"}) EXPECT_FALSE(readBoolean(text, &b)) << text;
}
