// The values of expressions over a table's columns, against NumPy 2.5.3 (tests/oracle/expression_values.json, written
// by tools/oracle/make_expression_values_oracle.py).
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <cstring>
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
        std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/expression_values.json", std::ios::binary);
        std::ostringstream text;
        text << in.rdbuf();
        return *support::parseJson(text.str(), nullptr);
    }();
    return o;
}

double fromBits(const std::string& hex) {
    const std::uint64_t bits = std::strtoull(hex.c_str(), nullptr, 16);
    double value;
    std::memcpy(&value, &bits, sizeof value);
    return value;
}

ColumnType typeOf(const Json& column) {
    const std::string name = column.find("type")->asString();
    return name == "integer" ? ColumnType::Integer : name == "real" ? ColumnType::Real : name == "boolean" ? ColumnType::Boolean :
           name == "text" ? ColumnType::Text : ColumnType::Time;
}

Column columnOf(const Json& written) {
    Column c(typeOf(written));
    for (const Json& v : written.find("rows")->items()) {
        if (v.type() == Json::Type::Null) c.appendMissing();
        else if (c.type() == ColumnType::Integer) c.appendInteger(std::strtoll(v.asString().c_str(), nullptr, 10));
        else if (c.type() == ColumnType::Time) c.appendTime(std::strtoll(v.asString().c_str(), nullptr, 10));
        else if (c.type() == ColumnType::Real) c.appendReal(fromBits(v.asString()));
        else if (c.type() == ColumnType::Boolean) c.appendBoolean(v.numberText() == "1");
        else c.appendText(v.asString());
    }
    return c;
}

const Table& oracleTable() {
    static const Table t = [] {
        Table table;
        std::string error;
        for (const Json& c : oracle().find("columns")->items()) table.addColumn(c.find("name")->asString(), columnOf(c), &error);
        return table;
    }();
    return t;
}

// Where two columns first differ, "" when they are equal: reals to the last bit (any NaN is a NaN), or within 1e-12 when
// not `exact`
std::string difference(const Column& got, const Column& want, bool exact) {
    if (got.type() != want.type()) return "type " + std::to_string(int(got.type())) + " instead of " + std::to_string(int(want.type()));
    if (got.size() != want.size()) return std::to_string(got.size()) + " rows";
    for (std::size_t i = 0; i < got.size(); ++i) {
        std::ostringstream at;
        at.precision(17);
        at << "row " << i << ": ";
        if (got.missing(i) != want.missing(i)) return at.str() + (got.missing(i) ? "missing" : "not missing");
        if (got.missing(i)) continue;
        switch (got.type()) {
        case ColumnType::Integer:
        case ColumnType::Time:
            if (got.integer(i) != want.integer(i)) return at << got.integer(i) << " instead of " << want.integer(i), at.str();
            break;
        case ColumnType::Real:
            if (std::isnan(got.real(i)) && std::isnan(want.real(i))) break;
            if (!testing_support::sameNumber(got.real(i), want.real(i), exact)) return at << got.real(i) << " instead of " << want.real(i), at.str();
            break;
        case ColumnType::Boolean:
            if (got.boolean(i) != want.boolean(i)) return at << got.boolean(i), at.str();
            break;
        case ColumnType::Text:
            if (got.text(i) != want.text(i)) return at << got.text(i) << " instead of " << want.text(i), at.str();
            break;
        }
    }
    return "";
}

// Every case of the oracle's list: the column is NumPy's, or both refuse; and the type is known without the values
void compareAll(const std::string& list, bool (*exact)(const std::string&)) {
    int taken = 0;
    for (const Json& c : oracle().find(list)->items()) {
        const std::string text = c.find("text")->asString();
        const Json& want = *c.find("column");
        ExpressionError error;
        const auto got = evaluateExpression(text, oracleTable(), &error);
        if (want.type() == Json::Type::Null) {
            EXPECT_FALSE(got) << text;
            EXPECT_FALSE(error.message.empty()) << text;
            EXPECT_LT(error.begin, error.end) << text;
            EXPECT_LE(error.end, text.size()) << text;
            continue;
        }
        ++taken;
        if (!got) {
            ADD_FAILURE() << text << ": " << error.message;
            continue;
        }
        EXPECT_EQ(difference(*got, columnOf(want), exact(text)), "") << text;
        const auto type = checkExpression(text, oracleTable(), &error);
        EXPECT_TRUE(type && *type == got->type()) << text;
    }
    EXPECT_GT(taken, 100);
}

Table small() {
    Table t;
    std::string error;
    Column flux(ColumnType::Real), n(ColumnType::Integer), name(ColumnType::Text), when(ColumnType::Time);
    for (const double v : {1.0, 20.0, 300.0}) flux.appendReal(v);
    for (const int v : {-1, 0, 2}) n.appendInteger(v);
    for (const char* v : {"a", "b", "c"}) name.appendText(v);
    for (const std::int64_t day : {0, 1, 2}) when.appendTime(day * 86400000000000);
    t.addColumn("flux", flux, &error);
    t.addColumn("n", n, &error);
    t.addColumn("name", name, &error);
    t.addColumn("when", when, &error);
    return t;
}

std::string refusal(const std::string& text) {
    ExpressionError error;
    if (evaluateExpression(text, small(), &error)) return "";
    return error.message + " [" + std::to_string(error.begin) + ":" + std::to_string(error.end) + "]";
}

}  // namespace

TEST(ExpressionValues, OperatorsAreNumpys) {
    // only pow is the C library's
    compareAll("operators", [](const std::string& text) { return testing_support::kReferenceLibm || text.find("**") == std::string::npos; });
}

TEST(ExpressionValues, FunctionsAreNumpys) {
    compareAll("functions", [](const std::string& text) {
        const bool hyperbolic = text.find("sinh") != std::string::npos || text.find("cosh") != std::string::npos || text.find("arctanh") != std::string::npos;
        return testing_support::kReferenceLibm && (!hyperbolic || testing_support::kReferenceGlibc);
    });
}

TEST(ExpressionValues, FunctionsSayWhatTheyTake) {
    EXPECT_EQ(refusal("1 + np.sqrt(name)"), "np.sqrt does not work with a text [4:17]");
    EXPECT_EQ(refusal("np.sin(flux > 1)"), "np.sin does not work with a condition [0:16]");
    EXPECT_EQ(refusal("np.hypot(flux > 1, n > 0)"), "np.hypot does not work with a condition [0:25]");
    EXPECT_EQ(refusal("np.round(flux, n)"), "np.round takes a whole number of decimals, written as it is [15:16]");
    EXPECT_EQ(refusal("np.where(n, 1, 2)"), "np.where takes a condition here, not a whole number [9:10]");
    EXPECT_EQ(refusal("np.where(n > 0, name, 2)"), "np.where cannot make one column of a text and a whole number [0:24]");
    EXPECT_EQ(refusal("np.maximum(when, 2)"), "np.maximum does not work with a time and a whole number [0:19]");
}

TEST(ExpressionValues, RefusalsSayWhatAndWhere) {
    EXPECT_EQ(refusal("1 + (flux + name)"), "'+' does not work with a real number and a text [5:16]");
    EXPECT_EQ(refusal("flux & 1"), "'&' does not work with a real number and a whole number [0:8]");
    EXPECT_EQ(refusal("n and flux > 1"), "'and' takes conditions, not a whole number [0:1]");
    EXPECT_EQ(refusal("not flux"), "'not' takes a condition, not a real number [4:8]");
    EXPECT_EQ(refusal("name == 1"), "'==' does not work with a text and a whole number [0:9]");
    EXPECT_EQ(refusal("when - when"), "'-' does not work with a time and a time [0:11]");
    EXPECT_EQ(refusal("when > 'soon'"), "'soon' is not a date such as 2026-02-01 or 2026-02-01 12:30 [7:13]");
    EXPECT_EQ(refusal("-name"), "'-' does not work with a text [0:5]");
    EXPECT_EQ(refusal("~flux"), "'~' does not work with a real number [0:5]");
    EXPECT_EQ(refusal("2 ** n"), "a whole number to a negative power: write one of them as a real number, as 2.0 [0:6]");
    EXPECT_EQ(refusal("flux + 1 / 0"), "division by zero [7:12]");
    EXPECT_EQ(refusal("n + 2 ** 64"), "this whole number needs more than 64 bits [4:11]");
    EXPECT_EQ(refusal("flux +"), "something is missing here [6:6]");
}

TEST(ExpressionValues, TheTypeIsKnownBeforeTheValues) {
    ExpressionError error;
    EXPECT_EQ(checkExpression("flux > 10", small(), &error), ColumnType::Boolean);
    EXPECT_EQ(checkExpression("n * 2", small(), &error), ColumnType::Integer);
    EXPECT_EQ(checkExpression("2 ** n", small(), &error), ColumnType::Integer);  // (its values are refused)
    EXPECT_FALSE(checkExpression("flux + name", small(), &error));
    EXPECT_EQ(error.begin, 0u);
}

TEST(ExpressionValues, TablesWithoutRowsAndConstants) {
    ExpressionError error;
    const auto five = evaluateExpression("5", small(), &error);
    ASSERT_TRUE(five);
    EXPECT_EQ(five->size(), 3u);
    EXPECT_EQ(five->integer(2), 5);
    const auto none = evaluateExpression("index + 0.5", Table(), &error);
    ASSERT_TRUE(none);
    EXPECT_EQ(none->size(), 0u);
    EXPECT_EQ(none->type(), ColumnType::Real);
}

TEST(ExpressionValues, OneRowThatIsMissing) {
    Table t;
    std::string message;
    Column x(ColumnType::Real);
    x.appendMissing();
    t.addColumn("x", x, &message);
    ExpressionError error;
    const auto got = evaluateExpression("x + 1", t, &error);
    ASSERT_TRUE(got) << error.message;
    EXPECT_TRUE(got->missing(0));
}

// Every part of a long sum is let go once it is used, and a missing row stays one
TEST(ExpressionValues, LongSums) {
    Table t;
    std::string message;
    Column x(ColumnType::Integer);
    for (int i = 0; i < 1000; ++i) i == 7 ? x.appendMissing() : void(x.appendInteger(i));
    t.addColumn("x", x, &message);
    std::string sum = "x";
    for (int i = 0; i < 20000; ++i) sum += "+x";
    ExpressionError error;
    const auto got = evaluateExpression(sum, t, &error);
    ASSERT_TRUE(got) << error.message;
    EXPECT_EQ(got->integer(3), 3 * 20001);
    EXPECT_TRUE(got->missing(7));
    EXPECT_EQ(got->missingCount(), 1u);
}
