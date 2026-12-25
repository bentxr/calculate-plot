// Tables written as CSV files, and read back.
#include "calculate-plot/tables.hpp"
#include "tables/values.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdint>
#include <limits>
#include <string>

using namespace calculate_plot;

namespace {

Table tableOf(const std::string& name, Column column) {
    Table t;
    std::string error;
    EXPECT_TRUE(t.addColumn(name, std::move(column), &error)) << error;
    return t;
}

}  // namespace

TEST(WriteCsv, EveryTypeWithMissingValues) {
    const std::string text = "ra,n,ok,kind,when\n"
                             "1.5,1,True,star,2026-01-01\n"
                             ",,,,\n"
                             "nan,-9223372036854775808,False,\"a, \"\"b\"\"\",2026-01-02T12:30:00\n"
                             "-inf,3,True,\"two\nlines\",1969-12-31T23:59:59.250000001\n"
                             "1e+300,4,True, spaces ,1677-09-21T00:12:43.145224193\n";
    const Table t = readText(text, TextFormat(), nullptr);
    ASSERT_EQ(t.column("ra")->type(), ColumnType::Real);
    ASSERT_EQ(t.column("n")->type(), ColumnType::Integer);
    ASSERT_EQ(t.column("ok")->type(), ColumnType::Boolean);
    ASSERT_EQ(t.column("when")->type(), ColumnType::Time);
    EXPECT_EQ(writeCsv(t), text);
}

// As Python's csv.writer with lineterminator="\n"
TEST(WriteCsv, QuotesWhatNeedsThem) {
    Column c(ColumnType::Text);
    for (const char* v : {"", "a\rb", "it's", "#a", "a;b\tc", "\xc3\xa9"}) c.appendText(v);
    EXPECT_EQ(writeCsv(tableOf("x,y", std::move(c))), "\"x,y\"\n\"\"\n\"a\rb\"\nit's\n#a\na;b\tc\n\xc3\xa9\n");
    EXPECT_EQ(writeCsv(Table()), "");
    EXPECT_EQ(writeCsv(tableOf("x", Column(ColumnType::Real))), "x\n");
}

TEST(WriteCsv, RealsComeBackToTheLastBit) {
    Column c(ColumnType::Real);
    for (const double v : {0.1, -0.0, 5e-324, 1.7976931348623157e308, 100.0, 1e16, 1.0 / 3.0}) c.appendReal(v);
    const Table t = tableOf("x", std::move(c));
    EXPECT_EQ(writeCsv(t), "x\n0.1\n-0.0\n5e-324\n1.7976931348623157e+308\n100.0\n1e+16\n0.3333333333333333\n");
    const Table back = readText(writeCsv(t), TextFormat(), nullptr);
    for (std::size_t i = 0; i < t.rows(); ++i) {
        EXPECT_EQ(back.column("x")->real(i), t.column("x")->real(i));
        EXPECT_EQ(std::signbit(back.column("x")->real(i)), std::signbit(t.column("x")->real(i)));
    }
}

TEST(WriteCsv, TimesComeBack) {
    constexpr std::int64_t kDay = 86400000000000, kMost = std::numeric_limits<std::int64_t>::max();
    std::vector<std::int64_t> times = {0, -1, 1, kMost, -kMost, 951782400000000000, 951868800000000000, 4107542400000000000};
    for (std::int64_t day = -106000; day < 106000; day += 37) times.push_back(day * kDay + day * 7919);
    for (const std::int64_t t : times) {
        std::int64_t back = 0;
        bool hasZone = false;
        ASSERT_TRUE(tables::readTime(tables::writtenTime(t), &back, &hasZone)) << t << " " << tables::writtenTime(t);
        ASSERT_EQ(back, t) << tables::writtenTime(t);
        ASSERT_FALSE(hasZone);
    }
    EXPECT_EQ(tables::writtenTime(951782400000000000), "2000-02-29");
    EXPECT_EQ(tables::writtenTime(-1), "1969-12-31T23:59:59.999999999");
    EXPECT_EQ(tables::writtenTime(1500000000), "1970-01-01T00:00:01.5");
}
