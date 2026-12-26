#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>

using namespace calculate_plot;

TEST(TableColumn, KeepsTheValuesOfEachType) {
    Column integers(ColumnType::Integer), reals(ColumnType::Real), booleans(ColumnType::Boolean), texts(ColumnType::Text), times(ColumnType::Time);
    const std::int64_t big = std::numeric_limits<std::int64_t>::max();  // (no double holds it)
    EXPECT_TRUE(integers.appendInteger(big));
    EXPECT_TRUE(reals.appendReal(-0.0));
    EXPECT_TRUE(booleans.appendBoolean(true));
    EXPECT_TRUE(booleans.appendBoolean(false));
    EXPECT_TRUE(texts.appendText("Vega"));
    EXPECT_TRUE(texts.appendText(""));
    EXPECT_TRUE(texts.appendText(std::string("a\0b\xC3\xB1", 5)));
    EXPECT_TRUE(times.appendTime(-1));  // one nanosecond before 1970
    EXPECT_EQ(integers.integer(0), big);
    EXPECT_TRUE(std::signbit(reals.real(0)));
    EXPECT_TRUE(booleans.boolean(0));
    EXPECT_FALSE(booleans.boolean(1));
    EXPECT_EQ(texts.text(0), "Vega");
    EXPECT_EQ(texts.text(1), "");
    EXPECT_EQ(texts.text(2), std::string("a\0b\xC3\xB1", 5));
    EXPECT_EQ(times.time(0), -1);
    EXPECT_EQ(texts.size(), 3u);
    EXPECT_EQ(texts.type(), ColumnType::Text);
}

TEST(TableColumn, RefusesAValueOfAnotherType) {
    Column c(ColumnType::Integer);
    EXPECT_FALSE(c.appendReal(1));
    EXPECT_FALSE(c.appendBoolean(true));
    EXPECT_FALSE(c.appendText("1"));
    EXPECT_FALSE(c.appendTime(1));
    EXPECT_EQ(c.size(), 0u);
    EXPECT_FALSE(Column(ColumnType::Time).appendInteger(1));
}

TEST(TableColumn, MissingIsNotNaN) {
    Column c(ColumnType::Real);
    c.appendReal(std::nan(""));
    c.appendMissing();
    c.appendReal(2);
    EXPECT_FALSE(c.missing(0));
    EXPECT_TRUE(c.missing(1));
    EXPECT_FALSE(c.missing(2));
    EXPECT_EQ(c.missingCount(), 1u);
    EXPECT_EQ(c.size(), 3u);
    EXPECT_TRUE(std::isnan(c.real(1)));  // (what a reader that does not ask gets: not a number that looks measured)
    EXPECT_EQ(c.real(2), 2);
}

// The validity words hold 64 rows each: every place of the first missing row around their edges
TEST(TableColumn, MissingRowsAnywhere) {
    for (const std::size_t first : {0u, 1u, 63u, 64u, 65u, 127u, 128u, 200u}) {
        Column c(ColumnType::Integer);
        for (std::size_t i = 0; i < 300; ++i) {
            if (i == first || (i > first && i % 7 == 0))
                c.appendMissing();
            else
                c.appendInteger(std::int64_t(i));
        }
        std::size_t count = 0;
        for (std::size_t i = 0; i < 300; ++i) {
            const bool expected = i == first || (i > first && i % 7 == 0);
            count += expected;
            ASSERT_EQ(c.missing(i), expected) << first << " " << i;
            ASSERT_EQ(c.integer(i), expected ? 0 : std::int64_t(i)) << first << " " << i;
        }
        EXPECT_EQ(c.missingCount(), count);
    }
}

TEST(TableColumn, MissingInEveryType) {
    for (const ColumnType type : {ColumnType::Integer, ColumnType::Real, ColumnType::Boolean, ColumnType::Text, ColumnType::Time}) {
        Column c(type);
        c.appendMissing();
        EXPECT_EQ(c.size(), 1u);
        EXPECT_TRUE(c.missing(0));
    }
    Column t(ColumnType::Text);
    t.appendText("a");
    t.appendMissing();
    t.appendText("b");
    EXPECT_EQ(t.text(1), "");
    EXPECT_EQ(t.text(2), "b");
}

TEST(TableColumn, SliceKeepsTheRowsOfTheMask) {
    Column c(ColumnType::Text);
    c.unit = "mag";
    c.description = "Brightness";
    c.appendText("a"), c.appendMissing(), c.appendText("ccc"), c.appendText("d");
    const auto kept = c.slice({true, true, false, true});
    ASSERT_TRUE(kept);
    ASSERT_EQ(kept->size(), 3u);
    EXPECT_EQ(kept->type(), ColumnType::Text);
    EXPECT_EQ(kept->text(0), "a");
    EXPECT_TRUE(kept->missing(1));
    EXPECT_EQ(kept->text(2), "d");
    EXPECT_EQ(kept->missingCount(), 1u);
    EXPECT_EQ(kept->unit, "mag");
    EXPECT_EQ(kept->description, "Brightness");
    EXPECT_FALSE(c.slice({true}));  // a mask of another length
    const auto none = c.slice({false, false, false, false});
    ASSERT_TRUE(none);
    EXPECT_EQ(none->size(), 0u);
}

TEST(TableColumn, SliceOfEveryType) {
    Column i(ColumnType::Integer), r(ColumnType::Real), b(ColumnType::Boolean), t(ColumnType::Time);
    for (int k = 0; k < 3; ++k) i.appendInteger(k), r.appendReal(k + .5), b.appendBoolean(k == 2), t.appendTime(k * 10);
    const std::vector<bool> last{false, false, true};
    EXPECT_EQ(i.slice(last)->integer(0), 2);
    EXPECT_EQ(r.slice(last)->real(0), 2.5);
    EXPECT_TRUE(b.slice(last)->boolean(0));
    EXPECT_EQ(t.slice(last)->time(0), 20);
}

namespace {

Column numbers(int rows) {
    Column c(ColumnType::Integer);
    for (int i = 0; i < rows; ++i) c.appendInteger(i);
    return c;
}

}  // namespace

TEST(Table, HoldsNamedColumnsInOrder) {
    Table t;
    std::string error;
    EXPECT_EQ(t.rows(), 0u);
    ASSERT_TRUE(t.addColumn("ra", numbers(3), &error)) << error;
    ASSERT_TRUE(t.addColumn("magnitude (V)", numbers(3), &error)) << error;
    EXPECT_EQ(t.rows(), 3u);
    EXPECT_EQ(t.columnNames(), (std::vector<std::string>{"ra", "magnitude (V)"}));
    ASSERT_NE(t.column("magnitude (V)"), nullptr);
    EXPECT_EQ(t.column("magnitude (V)")->integer(2), 2);
    EXPECT_EQ(t.column("RA"), nullptr);
    EXPECT_TRUE(t.describeColumn("ra", "deg", "Right ascension"));
    EXPECT_EQ(t.column("ra")->unit, "deg");
    EXPECT_EQ(t.column("ra")->description, "Right ascension");
    EXPECT_FALSE(t.describeColumn("dec", "deg", ""));
}

TEST(Table, RefusesColumnsThatDoNotFit) {
    Table t;
    std::string error;
    ASSERT_TRUE(t.addColumn("a", numbers(3), &error));
    EXPECT_FALSE(t.addColumn("b", numbers(2), &error));
    EXPECT_EQ(error, "column 'b' has 2 rows, the table has 3");
    EXPECT_FALSE(t.addColumn("a", numbers(3), &error));
    EXPECT_EQ(error, "the table already has a column 'a'");
    EXPECT_FALSE(t.addColumn("", numbers(3), &error));
    EXPECT_EQ(error, "a column needs a name");
    EXPECT_EQ(t.columnNames().size(), 1u);
}

// A table of columns without rows keeps to that number of rows too
TEST(Table, AColumnWithoutRowsFixesTheNumberOfRows) {
    Table t;
    std::string error;
    ASSERT_TRUE(t.addColumn("a", numbers(0), &error));
    EXPECT_FALSE(t.addColumn("b", numbers(1), &error));
    EXPECT_EQ(error, "column 'b' has 1 rows, the table has 0");
}

TEST(Table, SliceKeepsEveryColumnsRows) {
    Table t;
    std::string error;
    t.addColumn("a", numbers(4), &error);
    t.addColumn("b", numbers(4), &error);
    const auto kept = t.slice({false, true, false, true});
    ASSERT_TRUE(kept);
    EXPECT_EQ(kept->rows(), 2u);
    EXPECT_EQ(kept->columnNames(), t.columnNames());
    EXPECT_EQ(kept->column("b")->integer(1), 3);
    EXPECT_FALSE(t.slice({true}));
    EXPECT_EQ(t.rows(), 4u);
}

// Copies share the values, which never change, so that a table can be handed to other threads at no cost; what is told
// about a column in one copy is not told in another.
TEST(Table, ACopySharesItsColumns) {
    Table t;
    std::string error;
    Column flux(ColumnType::Real);
    flux.appendReal(1.5);
    ASSERT_TRUE(t.addColumn("flux", flux, &error));
    ASSERT_TRUE(t.addColumn("raw", flux, &error));
    Table copy = t;
    EXPECT_EQ(copy.column("flux"), t.column("flux"));
    const Column* before = t.column("flux");
    ASSERT_TRUE(copy.describeColumn("flux", "Jy", "flux density"));
    EXPECT_EQ(t.column("flux"), before);
    EXPECT_EQ(t.column("flux")->unit, "");
    EXPECT_EQ(copy.column("flux")->unit, "Jy");
    EXPECT_EQ(copy.column("flux")->real(0), 1.5);
    EXPECT_EQ(copy.column("raw"), t.column("raw"));
    ASSERT_TRUE(copy.addColumn("more", flux, &error));
    EXPECT_EQ(t.column("more"), nullptr);
}
