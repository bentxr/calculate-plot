// The columns of a table: computed from others, named, moved, removed and turned into another type.
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <string>
#include <vector>

using namespace calculate_plot;

namespace {

using Names = std::vector<std::string>;

Column reals(const std::vector<double>& values) {
    Column c(ColumnType::Real);
    for (const double v : values) c.appendReal(v);
    return c;
}

Column texts(const Names& values) {
    Column c(ColumnType::Text);
    for (const std::string& v : values) c.appendText(v);
    return c;
}

// flux, "my mag", n
Table stars() {
    Table t;
    t.name = "stars";
    std::string error;
    Column n(ColumnType::Integer);
    for (int i = 1; i <= 3; ++i) n.appendInteger(i);
    EXPECT_TRUE(t.addColumn("flux", reals({1, 10, 100}), &error) && t.addColumn("my mag", reals({5, 6, 7}), &error) && t.addColumn("n", n, &error)) << error;
    return t;
}

std::vector<double> realsOf(const Table& t, const std::string& name) {
    std::vector<double> out;
    const Column* c = t.column(name);
    for (std::size_t row = 0; c && c->type() == ColumnType::Real && row < c->size(); ++row) out.push_back(c->real(row));
    return out;
}

}  // namespace

TEST(DerivedColumns, AreComputedAndKeepTheirExpression) {
    Table t = stars();
    ExpressionError error;
    ASSERT_TRUE(t.addDerivedColumn("twice", "2 * flux", &error)) << error.message;
    EXPECT_EQ(realsOf(t, "twice"), (std::vector<double>{2, 20, 200}));
    EXPECT_EQ(t.columnExpression("twice"), "2 * flux");
    EXPECT_EQ(t.columnExpression("flux"), "");
    EXPECT_EQ(t.columnExpression("none"), "");
    EXPECT_FALSE(t.addDerivedColumn("bad", "2 * flix", &error));
    EXPECT_EQ(error.message, "there is no column 'flix'");
    EXPECT_EQ(error.begin, 4u);
    EXPECT_EQ(error.end, 8u);
    EXPECT_FALSE(t.addDerivedColumn("flux", "n", &error));
    EXPECT_EQ(error.message, "the table already has a column 'flux'");
    EXPECT_FALSE(t.addDerivedColumn("", "n", &error));
    EXPECT_EQ(t.columnNames(), (Names{"flux", "my mag", "n", "twice"}));
    // the first column of an empty table has no rows to be computed for
    Table empty;
    EXPECT_FALSE(empty.addDerivedColumn("a", "1", &error));
    // some of the rows: their values, no longer an expression (index would be another)
    ASSERT_TRUE(t.addDerivedColumn("row", "index", &error));
    const auto last = t.slice({false, false, true});
    EXPECT_EQ(last->columnExpression("row"), "");
    EXPECT_EQ(last->column("row")->integer(0), 2);
}

TEST(DerivedColumns, FollowWhatTheyUse) {
    Table t = stars();
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(t.addDerivedColumn("a", "flux + 1", &why));
    ASSERT_TRUE(t.addSubset("high", "a > 5", &why));
    ASSERT_TRUE(t.addDerivedColumn("b", "np.where(high, 1.0, 0.0)", &why));  // of a, through the subset
    ASSERT_TRUE(t.describeColumn("a", "Jy", "one more"));
    ASSERT_TRUE(t.moveColumn("b", 0));  // the order they are shown in is not the one they are computed in
    EXPECT_EQ(realsOf(t, "b"), (std::vector<double>{0, 1, 1}));
    ASSERT_TRUE(t.replaceColumn("flux", reals({9, 0, 0}), &error)) << error;
    EXPECT_EQ(realsOf(t, "a"), (std::vector<double>{10, 1, 1}));
    EXPECT_EQ(realsOf(t, "b"), (std::vector<double>{1, 0, 0}));
    EXPECT_EQ(t.column("a")->unit, "Jy");
    EXPECT_EQ(t.column("a")->description, "one more");
    // another expression: what uses it follows too
    ASSERT_TRUE(t.setColumnExpression("a", "n * 3.0", &why)) << why.message;
    EXPECT_EQ(realsOf(t, "a"), (std::vector<double>{3, 6, 9}));
    EXPECT_EQ(realsOf(t, "b"), (std::vector<double>{0, 1, 1}));
    EXPECT_EQ(t.column("a")->unit, "Jy");
    EXPECT_EQ(t.columnExpression("a"), "n * 3.0");
}

TEST(DerivedColumns, WhatDoesNotFitChangesNothing) {
    Table t = stars();
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(t.addDerivedColumn("a", "flux + 1", &why) && t.addDerivedColumn("b", "a * 2", &why) && t.addSubset("high", "b > 5", &why));
    EXPECT_FALSE(t.setColumnExpression("a", "b + 1", &why));
    EXPECT_EQ(why.message, "'a' would be made of itself");
    EXPECT_FALSE(t.setColumnExpression("a", "a + 1", &why));
    EXPECT_FALSE(t.setColumnExpression("a", "np.where(high, 1, 0)", &why));
    EXPECT_FALSE(t.setColumnExpression("a", "nothing", &why));
    EXPECT_EQ(why.message, "there is no column 'nothing'");
    EXPECT_FALSE(t.setColumnExpression("flux", "n", &why));  // it holds data
    EXPECT_FALSE(t.setColumnExpression("none", "n", &why));
    EXPECT_FALSE(t.replaceColumn("flux", texts({"x", "y", "z"}), &error));
    EXPECT_NE(error.find("'a'"), std::string::npos) << error;
    EXPECT_FALSE(t.replaceColumn("flux", reals({1}), &error));
    EXPECT_FALSE(t.replaceColumn("a", reals({1, 2, 3}), &error));  // it follows its expression
    EXPECT_FALSE(t.replaceColumn("none", reals({1, 2, 3}), &error));
    EXPECT_EQ(t.columnExpression("a"), "flux + 1");
    EXPECT_EQ(realsOf(t, "b"), (std::vector<double>{4, 22, 202}));
    // a subset that would no longer be a condition
    Table u = stars();
    ASSERT_TRUE(u.addSubset("high", "flux > 5", &why));
    EXPECT_FALSE(u.replaceColumn("flux", texts({"x", "y", "z"}), &error));
    EXPECT_NE(error.find("'high'"), std::string::npos) << error;
    EXPECT_EQ(u.column("flux")->type(), ColumnType::Real);
}

TEST(DerivedColumns, OfOneAnotherUpToALimit) {
    Table t = stars();
    ExpressionError why;
    std::string last = "flux";
    int made = 0;
    while (made < 200 && t.addDerivedColumn("c" + std::to_string(made), last + " + 1", &why)) last = "c" + std::to_string(made++);
    EXPECT_EQ(made, 50);
    EXPECT_EQ(why.message, "too many columns are made of one another");
    std::string error;
    ASSERT_TRUE(t.replaceColumn("flux", reals({0, 0, 0}), &error)) << error;
    EXPECT_EQ(realsOf(t, last), (std::vector<double>{50, 50, 50}));
    // subsets of the last one still leave a table that can be changed
    ASSERT_TRUE(t.addSubset("s0", last + " > 1", &why));
    for (int i = 1; i <= 50; ++i) ASSERT_TRUE(t.addSubset("s" + std::to_string(i), "~s" + std::to_string(i - 1), &why)) << why.message;
    EXPECT_TRUE(t.replaceColumn("flux", reals({1, 1, 1}), &error)) << error;
}

TEST(TableColumns, ARenamedOneIsRenamedInExpressions) {
    Table t = stars();
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(t.addDerivedColumn("d", "np.sqrt(flux)+flux*col(\"my mag\") + np.where(1 < flux < 5, 1, 0)", &why)) << why.message;
    ASSERT_TRUE(t.addSubset("s", "(flux > 5) & (n < 9)", &why));
    ASSERT_TRUE(t.addSubset("named", "col('my mag') == col( \"my mag\" )", &why)) << why.message;
    const std::vector<double> before = realsOf(t, "d");
    ASSERT_TRUE(t.renameColumn("flux", "the \"flux\"", &error)) << error;
    EXPECT_EQ(t.columnNames(), (Names{"the \"flux\"", "my mag", "n", "d"}));
    EXPECT_EQ(t.columnExpression("d"),
              "np.sqrt(col(\"the \\\"flux\\\"\"))+col(\"the \\\"flux\\\"\")*col(\"my mag\") + np.where(1 < col(\"the \\\"flux\\\"\") < 5, 1, 0)");
    EXPECT_EQ(t.subset("s")->expression, "(col(\"the \\\"flux\\\"\") > 5) & (n < 9)");
    ASSERT_TRUE(t.renameColumn("the \"flux\"", "flux", &error));
    ASSERT_TRUE(t.renameColumn("my mag", "sqrt", &error));  // a function is np.sqrt
    EXPECT_EQ(t.columnExpression("d"), "np.sqrt(flux)+flux*sqrt + np.where(1 < flux < 5, 1, 0)");
    EXPECT_EQ(t.subset("named")->expression, "sqrt == sqrt");
    EXPECT_EQ(realsOf(t, "d"), before);
    ASSERT_TRUE(t.setColumnExpression("d", t.columnExpression("d"), &why)) << why.message;  // it still means the same
    EXPECT_EQ(realsOf(t, "d"), before);
    ASSERT_TRUE(t.renameColumn("d", "e", &error));
    EXPECT_NE(t.columnExpression("e"), "");
    EXPECT_FALSE(t.renameColumn("flux", "n", &error));
    EXPECT_EQ(error, "the table already has a column 'n'");
    EXPECT_FALSE(t.renameColumn("flux", "s", &error));
    EXPECT_EQ(error, "the table already has a subset 's'");
    EXPECT_FALSE(t.renameColumn("flux", "", &error));
    EXPECT_FALSE(t.renameColumn("none", "x", &error));
    EXPECT_TRUE(t.renameColumn("flux", "flux", &error));
    EXPECT_EQ(t.columnNames(), (Names{"flux", "sqrt", "n", "e"}));
}

TEST(TableColumns, AreMoved) {
    Table t = stars();
    EXPECT_TRUE(t.moveColumn("n", 0));
    EXPECT_EQ(t.columnNames(), (Names{"n", "flux", "my mag"}));
    EXPECT_TRUE(t.moveColumn("n", 1));
    EXPECT_EQ(t.columnNames(), (Names{"flux", "n", "my mag"}));
    EXPECT_TRUE(t.moveColumn("flux", 99));  // after the last
    EXPECT_EQ(t.columnNames(), (Names{"n", "my mag", "flux"}));
    EXPECT_FALSE(t.moveColumn("none", 0));
}

TEST(TableColumns, AreRemovedUnlessSomethingUsesThem) {
    Table t = stars();
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(t.addDerivedColumn("a", "flux + n", &why) && t.addDerivedColumn("b", "a + 1", &why) && t.addSubset("s", "flux > 5", &why));
    EXPECT_EQ(t.columnUsers("flux"), (Names{"a", "s"}));
    EXPECT_EQ(t.columnUsers("b"), Names());
    EXPECT_FALSE(t.removeColumn("flux", &error));
    EXPECT_EQ(error, "'flux' is used by 'a', 's'");
    EXPECT_FALSE(t.removeColumn("none", &error));
    EXPECT_TRUE(t.removeColumn("my mag", &error));
    EXPECT_TRUE(t.removeColumn("b", &error));
    EXPECT_TRUE(t.removeColumn("a", &error));
    EXPECT_TRUE(t.removeColumn("n", &error));
    EXPECT_EQ(t.columnNames(), Names{"flux"});
}

// Other data for the same table: what the user made of the old is made again of the new
TEST(TableColumns, WhatWasMadeOfOtherData) {
    Table before = stars(), now;
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(before.addDerivedColumn("a", "flux + 1", &why) && before.addSubset("s", "a > 5", &why) && before.addDerivedColumn("b", "np.where(s, a, 0.0)", &why));
    ASSERT_TRUE(before.addSubset("rows", std::vector<bool>{true, false, true}, &why));
    before.describeColumn("flux", "Jy", "brightness");
    before.describeColumn("b", "Jy", "");
    before.moveColumn("b", 0);
    ASSERT_TRUE(now.addColumn("new", reals({0, 0, 0}), &error) && now.addColumn("n", reals({1, 2, 3}), &error) && now.addColumn("flux", reals({9, 3, 7}), &error));
    now.describeColumn("n", "s", "");
    ASSERT_TRUE(now.makeAsIn(before, &error)) << error;
    EXPECT_EQ(now.columnNames(), (Names{"b", "flux", "n", "a", "new"}));  // in the old order, what is new after it
    EXPECT_EQ(now.subsetNames(), (Names{"s", "rows"}));
    EXPECT_EQ(realsOf(now, "b"), (std::vector<double>{10, 0, 8}));
    EXPECT_EQ(now.column("flux")->unit, "Jy");
    EXPECT_EQ(now.column("b")->unit, "Jy");
    EXPECT_EQ(now.column("n")->unit, "s");  // its own
    Table without, shorter;
    ASSERT_TRUE(without.addColumn("n", reals({1, 2, 3}), &error));
    EXPECT_FALSE(without.makeAsIn(before, &error));
    EXPECT_EQ(error, "'a': there is no column 'flux'");
    EXPECT_EQ(without.columnNames(), Names{"n"});  // unchanged
    ASSERT_TRUE(shorter.addColumn("flux", reals({1}), &error));
    EXPECT_FALSE(shorter.makeAsIn(before, &error));
    EXPECT_EQ(error, "'rows': the subset has 3 rows, the table has 1");
}

// What is said of the whole table stays with its copies, and with its rows chosen
TEST(TableColumns, ParametersOfTheTable) {
    Table before = stars();
    before.parameters = {{"EPOCH", "2016.0", "yr", "of the positions"}};
    EXPECT_EQ(Table(before).parameters, before.parameters);
    EXPECT_EQ(before.head(1).parameters, before.parameters);
    EXPECT_EQ(before.slice(std::vector<bool>(before.rows(), true))->parameters, before.parameters);
    std::string error;
    Table now = stars();
    ASSERT_TRUE(now.makeAsIn(before, &error)) << error;
    EXPECT_EQ(now.parameters, before.parameters);
    Table own = stars();
    own.parameters = {{"EPOCH", "2000.0", "yr", ""}};
    ASSERT_TRUE(own.makeAsIn(before, &error)) << error;
    EXPECT_EQ(own.parameters[0].value, "2000.0");
}

// --- Another type

namespace {
std::string converted(const Column& from, ColumnType type, Unconverted* left = nullptr) {
    Unconverted none;
    const auto c = convertColumn(from, type, left ? left : &none);
    if (!c) return "no";
    EXPECT_EQ(c->type(), type);
    std::string out;
    for (std::size_t row = 0; row < c->size(); ++row) out += (row ? "|" : "") + (c->missing(row) ? "missing" : valueText(*c, row));
    return out;
}
}  // namespace

TEST(ConvertedColumns, FromText) {
    Column c = texts({" 12 ", "1.5", "NA", "", "x", "true", "2026-01-02"});
    c.appendMissing();
    c.unit = "m", c.description = "d";
    Unconverted left;
    EXPECT_EQ(converted(c, ColumnType::Integer, &left), "12|missing|missing|missing|missing|missing|missing|missing");
    EXPECT_EQ(left.count, 4u);  // (not those that say that they are missing)
    EXPECT_EQ(left.rows, (std::vector<std::size_t>{1, 4, 5, 6}));
    EXPECT_EQ(left.example, "1.5");
    EXPECT_EQ(converted(c, ColumnType::Real), "12.0|1.5|missing|missing|missing|missing|missing|missing");
    EXPECT_EQ(converted(c, ColumnType::Boolean), "missing|missing|missing|missing|missing|True|missing|missing");
    EXPECT_EQ(converted(c, ColumnType::Time), "missing|missing|missing|missing|missing|missing|2026-01-02|missing");
    EXPECT_EQ(converted(c, ColumnType::Text), " 12 |1.5|NA||x|true|2026-01-02|missing");
    EXPECT_EQ(convertColumn(c, ColumnType::Real, &left)->unit, "m");
    EXPECT_EQ(convertColumn(c, ColumnType::Real, &left)->description, "d");
    Column many(ColumnType::Text);
    for (int i = 0; i < 25; ++i) many.appendText("x");
    convertColumn(many, ColumnType::Real, &left);
    EXPECT_EQ(left.count, 25u);
    EXPECT_EQ(left.rows.size(), 10u);
}

TEST(ConvertedColumns, FromNumbersConditionsAndTimes) {
    const double inf = std::numeric_limits<double>::infinity(), two63 = 9223372036854775808.0;
    Unconverted left;
    const Column r = reals({1, 0, -2, 0.5, std::nan(""), inf, two63, -two63});
    EXPECT_EQ(converted(r, ColumnType::Integer, &left), "1|0|-2|missing|missing|missing|missing|-9223372036854775808");
    EXPECT_EQ(left.rows, (std::vector<std::size_t>{3, 4, 5, 6}));
    EXPECT_EQ(left.example, "0.5");
    EXPECT_EQ(converted(r, ColumnType::Boolean), "True|False|missing|missing|missing|missing|missing|missing");
    EXPECT_EQ(converted(reals({0.1, 1e300, -0.0}), ColumnType::Text), "0.1|1e+300|-0.0");
    Column i(ColumnType::Integer), b(ColumnType::Boolean), t(ColumnType::Time);
    i.appendInteger(1), i.appendInteger((std::int64_t(1) << 53) + 1), i.appendMissing(), i.appendInteger(std::numeric_limits<std::int64_t>::max());
    EXPECT_EQ(converted(i, ColumnType::Real, &left), "1.0|9007199254740992.0|missing|9.223372036854776e+18");
    EXPECT_EQ(left.count, 0u);
    EXPECT_EQ(left.rounded, 2u);
    EXPECT_EQ(converted(i, ColumnType::Boolean, &left), "True|missing|missing|missing");
    EXPECT_EQ(left.count, 2u);
    EXPECT_EQ(left.rounded, 0u);
    b.appendBoolean(true), b.appendBoolean(false);
    EXPECT_EQ(converted(b, ColumnType::Integer), "1|0");
    EXPECT_EQ(converted(b, ColumnType::Real), "1.0|0.0");
    EXPECT_EQ(converted(b, ColumnType::Text), "True|False");
    t.appendTime(1);
    EXPECT_EQ(converted(t, ColumnType::Text), "1970-01-01T00:00:00.000000001");
    // a time is no number, nor a number a time: from when, and in what?
    for (const ColumnType type : {ColumnType::Integer, ColumnType::Real, ColumnType::Boolean}) {
        EXPECT_EQ(converted(t, type), "no");
        EXPECT_FALSE(canConvert(ColumnType::Time, type));
        EXPECT_FALSE(canConvert(type, ColumnType::Time));
    }
    EXPECT_EQ(converted(i, ColumnType::Time), "no");
    EXPECT_TRUE(canConvert(ColumnType::Text, ColumnType::Time));
    EXPECT_TRUE(canConvert(ColumnType::Time, ColumnType::Time));
}
