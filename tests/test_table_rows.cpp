// The rows of a table: their order by a column, and one value written by hand.
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <random>
#include <string>
#include <vector>

using namespace calculate_plot;
using Rows = std::vector<std::size_t>;

TEST(TableRows, InTheOrderOfAColumn) {
    const double nan = std::nan(""), inf = HUGE_VAL;
    Column r(ColumnType::Real);
    for (const double v : {2.0, nan, -inf, 2.0, inf, -0.0, 0.0}) r.appendReal(v);
    r.appendMissing();
    EXPECT_EQ(rowOrder(r, false), (Rows{2, 5, 6, 0, 3, 4, 1, 7}));  // NaN after the numbers, as NumPy sorts them; what is missing last
    EXPECT_EQ(rowOrder(r, true), (Rows{4, 0, 3, 5, 6, 2, 1, 7}));   // the same equal ones first, the same ones last
    Column i(ColumnType::Integer), b(ColumnType::Boolean), t(ColumnType::Text), w(ColumnType::Time);
    i.appendMissing(), i.appendInteger(9007199254740993), i.appendInteger(9007199254740992), i.appendInteger(-1);
    EXPECT_EQ(rowOrder(i, false), (Rows{3, 2, 1, 0}));  // (no double tells the two apart)
    b.appendBoolean(true), b.appendBoolean(false), b.appendBoolean(true);
    EXPECT_EQ(rowOrder(b, false), (Rows{1, 0, 2}));
    for (const char* s : {"b", "\xc3\xa1", "B", "", "a", "ab"}) t.appendText(s);
    EXPECT_EQ(rowOrder(t, false), (Rows{3, 2, 4, 5, 0, 1}));  // by the characters' numbers
    w.appendTime(5), w.appendTime(-5);
    EXPECT_EQ(rowOrder(w, false), (Rows{1, 0}));
    EXPECT_EQ(rowOrder(Column(ColumnType::Real), false), Rows());
}

TEST(TableRows, ManyRowsAreEachThereOnce) {
    std::mt19937 random(3);
    Column c(ColumnType::Real);
    for (int k = 0; k < 20000; ++k) random() % 9 == 0 ? c.appendMissing() : void(c.appendReal(random() % 500));
    for (const bool descending : {false, true}) {
        Rows rows = rowOrder(c, descending);
        for (std::size_t k = 1; k < rows.size(); ++k) {
            const std::size_t a = rows[k - 1], z = rows[k];
            if (c.missing(z) || c.missing(a)) {
                ASSERT_TRUE(c.missing(z));
                continue;
            }
            ASSERT_TRUE(descending ? c.real(a) >= c.real(z) : c.real(a) <= c.real(z));
            if (c.real(a) == c.real(z)) {
                ASSERT_LT(a, z);
            }
        }
        std::sort(rows.begin(), rows.end());
        for (std::size_t k = 0; k < rows.size(); ++k) ASSERT_EQ(rows[k], k);
    }
}

TEST(TableRows, AValueWrittenByHand) {
    const auto texts = [](const Column& c) {
        std::string out;
        for (std::size_t row = 0; row < c.size(); ++row) out += (row ? "|" : "") + (c.missing(row) ? "missing" : valueText(c, row));
        return out;
    };
    Column t(ColumnType::Text);
    t.appendText("a"), t.appendText("bb"), t.appendMissing(), t.appendText("d");
    t.unit = "u";
    EXPECT_EQ(texts(*withValue(t, 1, "NA, \xc3\xa9")), "a|NA, \xc3\xa9|missing|d");  // a text is what is written
    EXPECT_EQ(texts(*withValue(t, 2, "c")), "a|bb|c|d");
    EXPECT_EQ(withValue(t, 2, "c")->missingCount(), 0u);
    EXPECT_EQ(texts(*withValue(t, 0, "")), "missing|bb|missing|d");
    EXPECT_EQ(texts(*withValue(t, 3, "")), "a|bb|missing|missing");
    EXPECT_EQ(withValue(t, 0, "")->unit, "u");
    Column r(ColumnType::Real), i(ColumnType::Integer), b(ColumnType::Boolean), w(ColumnType::Time);
    for (int k = 0; k < 70; ++k) r.appendReal(k), i.appendInteger(k);
    EXPECT_EQ(withValue(r, 65, " 1e3 ")->real(65), 1000);
    EXPECT_TRUE(std::isnan(withValue(r, 65, "nan")->real(65)));
    EXPECT_FALSE(withValue(r, 65, "nan")->missing(65));
    const auto gone = withValue(r, 65, "NA");
    EXPECT_TRUE(gone->missing(65));
    EXPECT_EQ(gone->missingCount(), 1u);
    EXPECT_FALSE(gone->missing(64));
    EXPECT_EQ(withValue(*gone, 65, "-")->missingCount(), 1u);
    const auto back = withValue(*gone, 65, "7");
    EXPECT_EQ(back->missingCount(), 0u);
    EXPECT_EQ(back->real(65), 7);
    EXPECT_FALSE(withValue(r, 65, "x").has_value());
    EXPECT_FALSE(withValue(i, 0, "1.5").has_value());
    EXPECT_FALSE(withValue(i, 70, "1").has_value());  // no such row
    b.appendBoolean(false), w.appendTime(0);
    EXPECT_TRUE(withValue(b, 0, "TRUE")->boolean(0));
    EXPECT_EQ(texts(*withValue(w, 0, "2026-12-26")), "2026-12-26");
}

TEST(TableRows, TheFirstOnesAreASlice) {
    Table t = readText("a,b\n1,x\n,\n3,z\n", {}, nullptr);
    t.name = "t";
    t.describeColumn("a", "m", "a length");
    for (std::size_t n = 0; n <= 4; ++n) {
        std::vector<bool> first(3, false);
        std::fill_n(first.begin(), std::min<std::size_t>(n, 3), true);
        const Table head = t.head(n), slice = *t.slice(first);
        EXPECT_EQ(head.rows(), std::min<std::size_t>(n, 3));
        EXPECT_EQ(writeCsv(head), writeCsv(slice)) << n;
        EXPECT_EQ(head.name, "t");
        EXPECT_EQ(head.column("a")->unit, "m");
        EXPECT_EQ(head.column("a")->description, "a length");
        EXPECT_EQ(head.column("b")->type(), t.column("b")->type());
    }
}
