// Subsets of a table's rows, and regions drawn on a plot against matplotlib's Path.contains_points
// (tests/oracle/regions.json, written by tools/oracle/make_regions_oracle.py).
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using namespace calculate_plot;

namespace {

// x: 0 1 2 missing 4, name: a b a b a
Table small() {
    Table t;
    std::string error;
    Column x(ColumnType::Real), name(ColumnType::Text);
    for (int i = 0; i < 5; ++i) {
        i == 3 ? x.appendMissing() : void(x.appendReal(i));
        name.appendText(i % 2 ? "b" : "a");
    }
    t.addColumn("x", x, &error);
    t.addColumn("name", name, &error);
    return t;
}

// The rows of a condition, as "01001", or why it is refused
std::string rows(const Table& t, const std::string& expression) {
    ExpressionError error;
    const auto mask = subsetRows(t, expression, &error);
    if (!mask) return error.message + " [" + std::to_string(error.begin) + ":" + std::to_string(error.end) + "]";
    std::string out;
    for (const bool in : *mask) out += in ? '1' : '0';
    return out;
}

std::string refusal(Table t, const std::string& name, const std::string& expression) {
    ExpressionError error;
    return t.addSubset(name, expression, &error) ? "" : error.message;
}

}  // namespace

TEST(Subsets, ByExpressionByRowsAndCombined) {
    Table t = small();
    ExpressionError error;
    ASSERT_TRUE(t.addSubset("high", "x > 1", &error)) << error.message;
    ASSERT_TRUE(t.addSubset("picked", std::vector<bool>{true, false, true, true, false}, &error)) << error.message;
    ASSERT_TRUE(t.addSubset("both", "high & picked", &error)) << error.message;
    EXPECT_EQ(rows(t, "high"), "00101");
    EXPECT_EQ(rows(t, "picked"), "10110");
    EXPECT_EQ(rows(t, "both"), "00100");
    EXPECT_EQ(rows(t, "high | picked"), "10101");  // row 3: x is missing, so whether it is high is not known
    EXPECT_EQ(rows(t, "not high"), "11000");       // (nor whether it is not)
    EXPECT_EQ(rows(t, "~both & (name == 'a')"), "10001");
    EXPECT_EQ(rows(t, "np.where(picked, index, 0) > 1"), "00110");
    EXPECT_EQ(rows(t, "True"), "11111");
    EXPECT_EQ(t.subsetNames(), (std::vector<std::string>{"high", "picked", "both"}));
    EXPECT_EQ(t.subset("high")->expression, "x > 1");
    EXPECT_EQ(t.subset("picked")->expression, "");
    EXPECT_EQ(t.subset("none"), nullptr);
    EXPECT_EQ(rows(t, "x"), "a subset needs a condition, not a real number [0:1]");
}

TEST(Subsets, NamesAndConditionsThatAreRefused) {
    Table t = small();
    ExpressionError error;
    ASSERT_TRUE(t.addSubset("high", "x > 1", &error));
    EXPECT_EQ(refusal(t, "x", "x > 1"), "the table already has a column 'x'");
    EXPECT_EQ(refusal(t, "high", "x > 1"), "the table already has a subset 'high'");
    EXPECT_EQ(refusal(t, "very high", "x > 1"), "a subset's name is letters without accents, digits and _, and does not begin with a digit: 'very high'");
    EXPECT_EQ(refusal(t, "index", "x > 1"), "'index' means something else in an expression");
    EXPECT_EQ(refusal(t, "sum", "x + 1"), "a subset needs a condition, not a real number");
    EXPECT_EQ(refusal(t, "new", "new & high"), "there is no column 'new'");
    EXPECT_FALSE(t.addSubset("short", std::vector<bool>{true}, &error));
    EXPECT_EQ(error.message, "the subset has 1 rows, the table has 5");
    std::string message;
    Column c(ColumnType::Real);
    for (int i = 0; i < 5; ++i) c.appendReal(i);
    EXPECT_FALSE(t.addColumn("high", c, &message));
    EXPECT_EQ(message, "the table already has a subset 'high'");
}

// Each subset is computed once however many times it is used, and a chain of them has a limit
TEST(Subsets, UsingOneAnother) {
    Table t = small();
    ExpressionError error;
    ASSERT_TRUE(t.addSubset("s0", "x >= 0", &error));
    int added = 0;
    for (int i = 1; i < 200; ++i, ++added) {
        const std::string before = "s" + std::to_string(i - 1);
        if (!t.addSubset("s" + std::to_string(i), before + " & " + before + " & " + before, &error)) break;
    }
    EXPECT_EQ(error.message, "too many subsets are made of one another");
    EXPECT_GE(added, 40);
    EXPECT_EQ(rows(t, "s40"), "11101");
}

TEST(Subsets, AreNamesToComplete) {
    Table t = small();
    ExpressionError error;
    t.addSubset("high", "x > 1", &error);
    const auto names = expressionNames(t);
    ASSERT_GT(names.size(), 3u);
    EXPECT_EQ(names[2].text, "high");
    EXPECT_EQ(names[2].kind, ExpressionName::Kind::Subset);
}

// A failure that only the values show is told at the subset's name
TEST(Subsets, ErrorsOfTheOneUsed) {
    Table t = small();
    ExpressionError error;
    ASSERT_TRUE(t.addSubset("odd", "2 ** (index - 1) > 1", &error)) << error.message;
    EXPECT_EQ(rows(t, "(x > 0) & odd"),
              "in the subset 'odd': a whole number to a negative power: write one of them as a real number, as 2.0 [10:13]");
}

TEST(Regions, PointsInsideAreMatplotlibs) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/regions.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    const auto oracle = support::parseJson(text.str(), nullptr);
    ASSERT_TRUE(oracle);
    Table t;
    std::string message;
    Column x(ColumnType::Real), y(ColumnType::Real);
    for (const auto& p : oracle->find("points")->items()) {
        x.appendReal(std::strtod(p[0].asString().c_str(), nullptr));
        y.appendReal(std::strtod(p[1].asString().c_str(), nullptr));
    }
    t.addColumn("ra", x, &message);
    t.addColumn("my dec", y, &message);
    for (const auto& r : oracle->find("regions")->items()) {
        std::vector<std::pair<double, double>> polygon;
        for (const auto& c : r.find("polygon")->items()) polygon.emplace_back(c[0].asNumber(), c[1].asNumber());
        const std::string expression = polygonExpression("ra", "col(\"my dec\")", polygon);
        EXPECT_EQ(rows(t, expression), r.find("inside")->asString()) << expression;
    }
    EXPECT_GT(oracle->find("regions")->size(), 80u);
}

TEST(Regions, AreWrittenAsPython) {
    EXPECT_EQ(polygonExpression("x", "y", {{0, 0}, {1.5, -2}, {1e-7, 3}}),
              "Path([(0.0, 0.0), (1.5, -2.0), (1e-07, 3.0)]).contains_points(np.column_stack((x, y)))");
    EXPECT_EQ(boxExpression("x", 2, 1, "col(\"my y\")", 0.1, 5), "(x >= 1.0) & (x <= 2.0) & (col(\"my y\") >= 0.1) & (col(\"my y\") <= 5.0)");
    EXPECT_EQ(boxExpression("x + 1", 0, 1, "col(\"a\") + col(\"b\")", 0, 1),
              "((x + 1) >= 0.0) & ((x + 1) <= 1.0) & ((col(\"a\") + col(\"b\")) >= 0.0) & ((col(\"a\") + col(\"b\")) <= 1.0)");
    const double inf = std::numeric_limits<double>::infinity();
    EXPECT_EQ(boxExpression("x", -inf, 1, "x", 0, inf), "(x >= -np.inf) & (x <= 1.0) & (x >= 0.0) & (x <= np.inf)");
}

TEST(Regions, InExpressions) {
    const Table t = small();
    const auto region = [](const std::string& points, const std::string& xy = "x, index") {
        return "Path([" + points + "]).contains_points(np.column_stack((" + xy + ")))";
    };
    EXPECT_EQ(rows(t, region("(-1, -1), (3, -1), (3, 3), (-1, 3)")), "11100");
    EXPECT_EQ(rows(t, "~" + region("(-1, -1), (3, -1), (3, 3), (-1, 3),") + " & (name == 'a')"), "00001");
    EXPECT_EQ(rows(t, region("(0, 0), (1, 1)")), "a region needs at least three points [0:67]");
    EXPECT_EQ(rows(t, region("(0, 0), (1, x), (2, 2)")), "unexpected 'x' [18:19]");
    EXPECT_EQ(rows(t, region("(0, 0), (1, 1e999), (2, 2)")), "a region's points must be finite [18:23]");
    EXPECT_EQ(rows(t, region("(0, 0), (1, 0), (2, 2)", "x, name")), "a region is of numbers, not a text [0:74]");
    EXPECT_EQ(rows(t, "Path([(0, 0)"), "something is missing here [12:12]");
    EXPECT_EQ(rows(t, "Path > 1"), "there is no column 'Path' [0:4]");
}

namespace {

// "high" is x > 1, "both" is made of it, and "top" a column made of it
Table made() {
    Table t = small();
    ExpressionError error;
    EXPECT_TRUE(t.addSubset("high", "x > 1", &error)) << error.message;
    EXPECT_TRUE(t.addSubset("both", "high & (name == \"a\")", &error)) << error.message;
    EXPECT_TRUE(t.addDerivedColumn("top", "np.where(high, x, 0)", &error)) << error.message;
    return t;
}

}  // namespace

TEST(ChangedSubsets, WhatIsMadeOfOneFollowsItsCondition) {
    Table t = made();
    ExpressionError error;
    ASSERT_TRUE(t.setSubset("high", "x > 2", &error)) << error.message;
    EXPECT_EQ(rows(t, "both"), "00001");
    EXPECT_EQ(t.column("top")->real(2), 0);
    EXPECT_EQ(t.column("top")->real(4), 4);
    ASSERT_TRUE(t.setSubset("high", std::vector<bool>{true, true, true, false, false}, &error)) << error.message;
    EXPECT_EQ(t.subset("high")->expression, "");
    EXPECT_EQ(rows(t, "both"), "10100");
    EXPECT_EQ(t.column("top")->real(1), 1);
    ASSERT_TRUE(t.setSubset("high", "x < 1", &error)) << error.message;  // a condition again
    EXPECT_TRUE(t.subset("high")->rows.empty());
    EXPECT_EQ(t.subsetNames(), (std::vector<std::string>{"high", "both"}));
}

TEST(ChangedSubsets, OneMayUseWhatCameAfterIt) {
    Table t = made();
    ExpressionError error;
    ASSERT_TRUE(t.addSubset("late", "x < 4", &error));
    ASSERT_TRUE(t.setSubset("high", "late & (x > 0)", &error)) << error.message;
    EXPECT_EQ(rows(t, "both"), "00100");
    EXPECT_EQ(t.subsetNames(), (std::vector<std::string>{"high", "both", "late"}));  // (where they were)
    EXPECT_EQ(t.subset("late")->depth, 0);
    EXPECT_EQ(t.subset("high")->depth, 1);
    EXPECT_EQ(t.subset("both")->depth, 2);
}

TEST(ChangedSubsets, WhatCannotBeChangesNothing) {
    Table t = made();
    ExpressionError error;
    std::string why;
    const auto refused = [&](bool changed) {
        EXPECT_FALSE(changed);
        EXPECT_EQ(t.subset("high")->expression, "x > 1");
        EXPECT_EQ(rows(t, "both"), "00101");
        return error.message;
    };
    EXPECT_EQ(refused(t.setSubset("high", "high", &error)), "'high' would be made of itself");
    EXPECT_EQ(refused(t.setSubset("high", "~both", &error)), "'high' would be made of itself");
    EXPECT_EQ(refused(t.setSubset("high", "top > 1", &error)), "'high' would be made of itself");  // by way of a column
    refused(t.setSubset("high", "x + 1", &error));
    EXPECT_NE(refused(t.setSubset("high", "x > y", &error)), "");
    EXPECT_EQ(error.begin, 4u);
    refused(t.setSubset("high", std::vector<bool>{true}, &error));
    EXPECT_EQ(refused(t.setSubset("none", "x > 1", &error)), "there is no subset 'none'");
    refused(t.renameSubset("high", "both", &error));
    refused(t.renameSubset("high", "x", &error));
    refused(t.renameSubset("high", "two words", &error));
    EXPECT_FALSE(t.removeSubset("high", &why));
    EXPECT_EQ(why, "'high' is used by 'top', 'both'");
    EXPECT_FALSE(t.removeSubset("none", &why));
    EXPECT_EQ(t.subsetUsers("high"), (std::vector<std::string>{"top", "both"}));
    // no more of them, one within another, than when they are added
    std::string last = "both";
    int count = 0;
    for (; count < 100 && t.addSubset("s" + std::to_string(count), last + " & (x > 0)", &error); ++count) last = "s" + std::to_string(count);
    EXPECT_LT(count, 100);
    ASSERT_TRUE(t.addSubset("free", "x > 0", &error));
    ASSERT_TRUE(t.addSubset("over", "free", &error));
    refused(t.setSubset("high", "over", &error));
}

TEST(ChangedSubsets, AreRenamedAndRemoved) {
    Table t = made();
    ExpressionError error;
    std::string why;
    ASSERT_TRUE(t.renameSubset("high", "upper", &error)) << error.message;
    EXPECT_EQ(t.subsetNames(), (std::vector<std::string>{"upper", "both"}));
    EXPECT_EQ(t.subset("both")->expression, "upper & (name == \"a\")");
    EXPECT_EQ(t.columnExpression("top"), "np.where(upper, x, 0)");
    EXPECT_EQ(rows(t, "both"), "00101");
    EXPECT_TRUE(t.renameSubset("upper", "upper", &error));
    EXPECT_TRUE(t.removeSubset("both", &why)) << why;
    EXPECT_TRUE(t.removeColumn("top", &why)) << why;
    EXPECT_TRUE(t.removeSubset("upper", &why)) << why;
    EXPECT_TRUE(t.subsetNames().empty());
}
