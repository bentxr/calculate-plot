// Reading a text file into a table.
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <string>
#include <vector>

using namespace calculate_plot;
using Kind = ImportNote::Kind;
using Lines = std::vector<std::size_t>;

namespace {

// The table's column, or an empty one (and a failure) when it has none of that name
const Column& columnOf(const Table& t, std::string_view name) {
    static const Column none(ColumnType::Text);
    const Column* found = t.column(name);
    EXPECT_NE(found, nullptr) << name;
    return found ? *found : none;
}

Table read(std::string_view text, std::vector<ImportNote>* notes) { return readText(text, inspectText(text).format, notes); }

}  // namespace

TEST(ReadText, ColumnsOfEveryType) {
    std::vector<ImportNote> notes;
    const Table t = read("name,n,flux,seen,day\nVega,1,0.5,true,1970-01-02\n\" M,31\",-2,3,False,1970-01-01T00:00:01Z\n", &notes);
    ASSERT_EQ(t.columnNames(), (std::vector<std::string>{"name", "n", "flux", "seen", "day"}));
    ASSERT_EQ(t.rows(), 2u);
    EXPECT_EQ(columnOf(t, "name").text(1), " M,31");
    EXPECT_EQ(columnOf(t, "n").integer(1), -2);
    EXPECT_EQ(columnOf(t, "flux").real(0), .5);
    EXPECT_EQ(columnOf(t, "flux").real(1), 3);
    EXPECT_TRUE(columnOf(t, "seen").boolean(0));
    // a time with a zone and one without do not go together: the column stays text, and says why
    EXPECT_EQ(columnOf(t, "day").type(), ColumnType::Text);
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, Kind::MixedColumn);
    EXPECT_EQ(notes[0].type, ColumnType::Time);
    EXPECT_EQ(notes[0].lines, (Lines{3}));
}

TEST(ReadText, Times) {
    std::vector<ImportNote> notes;
    const Table t = read("day\n1970-01-02\nNA\n1969-12-31\n", &notes);
    ASSERT_EQ(columnOf(t, "day").type(), ColumnType::Time);
    EXPECT_EQ(columnOf(t, "day").time(0), 86400000000000);
    EXPECT_TRUE(columnOf(t, "day").missing(1));
    EXPECT_EQ(columnOf(t, "day").time(2), -86400000000000);
    EXPECT_TRUE(notes.empty());
}

// "NA" is no number, so in a column of numbers it is a missing one; in a column of text it may be Namibia's code
TEST(ReadText, MissingValues) {
    std::vector<ImportNote> notes;
    const Table t = read("a,b,c\n1,DE,nan\n-,NA,NA\n,,1.5\n", &notes);
    EXPECT_EQ(columnOf(t, "a").type(), ColumnType::Integer);
    EXPECT_EQ(columnOf(t, "a").missingCount(), 2u);
    EXPECT_EQ(columnOf(t, "b").text(1), "NA");
    EXPECT_FALSE(columnOf(t, "b").missing(1));
    EXPECT_TRUE(columnOf(t, "b").missing(2));
    EXPECT_FALSE(columnOf(t, "c").missing(0));  // NaN was written: a value
    EXPECT_TRUE(std::isnan(columnOf(t, "c").real(0)));
    EXPECT_TRUE(columnOf(t, "c").missing(1));
    EXPECT_TRUE(notes.empty());
}

TEST(ReadText, SaysWhatKeptAColumnFromBeingNumbers) {
    std::string text = "x,who\n";
    for (int i = 0; i < 500; ++i) text += (i % 40 == 39 ? "bad" : std::to_string(i)) + ",a\n";
    std::vector<ImportNote> notes;
    const Table t = read(text, &notes);
    EXPECT_EQ(columnOf(t, "x").type(), ColumnType::Text);
    EXPECT_EQ(columnOf(t, "x").text(0), "0");
    ASSERT_EQ(notes.size(), 1u);  // (nothing about `who`: it is text all along)
    EXPECT_EQ(notes[0].kind, Kind::MixedColumn);
    EXPECT_EQ(notes[0].column, "x");
    EXPECT_EQ(notes[0].type, ColumnType::Integer);
    EXPECT_EQ(notes[0].count, 12u);
    EXPECT_EQ(notes[0].lines, (Lines{41, 81, 121, 161, 201, 241, 281, 321, 361, 401}));
}

TEST(ReadText, WholeNumbersTooLongAreReportedNotHidden) {
    std::vector<ImportNote> notes;
    const Table t = read("id\n1\n12345678901234567890\n", &notes);
    EXPECT_EQ(columnOf(t, "id").type(), ColumnType::Real);
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, Kind::RoundedIntegers);
    EXPECT_EQ(notes[0].count, 1u);
    EXPECT_EQ(notes[0].lines, (Lines{3}));
    notes.clear();
    read("x\n1.5\n12345678901234567890.0\n", &notes);  // (a real number loses nothing it promised)
    EXPECT_TRUE(notes.empty());
}

TEST(ReadText, ShortAndLongRows) {
    std::vector<ImportNote> notes;
    const Table t = read("a,b\n1,2\n3\n\n4,5,6\n7,8\n", &notes);
    ASSERT_EQ(t.columnNames(), (std::vector<std::string>{"a", "b", "column 3"}));
    EXPECT_EQ(t.rows(), 4u);  // (the empty line is no row)
    EXPECT_TRUE(columnOf(t, "b").missing(1));
    EXPECT_EQ(columnOf(t, "column 3").integer(2), 6);
    EXPECT_EQ(columnOf(t, "column 3").missingCount(), 3u);
    ASSERT_EQ(notes.size(), 2u);
    EXPECT_EQ(notes[0].kind, Kind::ShortRows);  // fewer than the names
    EXPECT_EQ(notes[0].count, 1u);
    EXPECT_EQ(notes[0].lines, (Lines{3}));
    EXPECT_EQ(notes[1].kind, Kind::LongRows);
    EXPECT_EQ(notes[1].lines, (Lines{5}));
}

TEST(ReadText, AnUnclosedQuote) {
    std::vector<ImportNote> notes;
    const Table t = read("a,b\n1,x\n2,\"y\n3,z\n", &notes);
    EXPECT_EQ(t.rows(), 2u);
    EXPECT_EQ(columnOf(t, "b").text(1), "y\n3,z\n");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, Kind::UnclosedQuote);
    EXPECT_EQ(notes[0].lines, (Lines{3}));
}

TEST(ReadText, TheFormatIsTheCallersToChange) {
    const std::string text = "# x y\n1,5 2\n2,5 -9\n";
    TextFormat format = inspectText(text).format;
    std::vector<ImportNote> notes;
    Table t = readText(text, format, &notes);
    EXPECT_EQ(columnOf(t, "x").real(1), 2.5);
    EXPECT_EQ(columnOf(t, "y").integer(1), -9);
    format.missing = {"-9"};
    t = readText(text, format, &notes);
    EXPECT_TRUE(columnOf(t, "y").missing(1));
    format.header = false;  // the comment is only a comment
    EXPECT_EQ(readText(text, format, &notes).columnNames()[0], "column 1");
    TextFormat names;  // the first row holds names, whatever inspectText would say
    EXPECT_EQ(readText("1,2\n3,4\n", names, &notes).columnNames(), (std::vector<std::string>{"1", "2"}));
}

TEST(ReadText, OtherEncodingsAndEmptyFiles) {
    std::vector<ImportNote> notes;
    EXPECT_EQ(columnOf(read("n\n\xB5m\n", &notes), "n").text(0), "\xC2\xB5m");
    EXPECT_EQ(read("", &notes).columnNames().size(), 0u);
    const Table header = read("a,b\n", &notes);
    EXPECT_EQ(header.columnNames().size(), 2u);
    EXPECT_EQ(header.rows(), 0u);
}

// A large file: every value where it belongs, in a time that grows with the size only (it takes well under a second; the
// limit is for a machine many times slower, and is not checked where a sanitizer slows the program down)
TEST(ReadText, TwoHundredThousandRows) {
    constexpr int kRows = 200000;
    std::string text = "id,x,y,name,seen,day,a,b,c,d,e,f\n";
    for (int i = 0; i < kRows; ++i) {
        const std::string n = std::to_string(i);
        text += n + "," + n + ".25,-" + n + "e-3,star " + n + (i % 2 ? ",true" : ",false") + ",2026-12-25T10:00:0" + std::to_string(i % 10);
        for (int k = 0; k < 6; ++k) text += "," + std::to_string(i * k) + (i % 3 ? ".5" : "");
        text += i % 5 ? "\n" : "\r\n";
    }
    std::vector<ImportNote> notes;
    const auto start = std::chrono::steady_clock::now();
    const Table t = read(text, &notes);
    const std::chrono::duration<double> took = std::chrono::steady_clock::now() - start;
    ASSERT_EQ(t.rows(), std::size_t(kRows));
    EXPECT_TRUE(notes.empty());
    for (const int i : {0, 1, 199, 200, 65535, 65536, kRows - 1}) {
        const std::size_t row = std::size_t(i);
        EXPECT_EQ(columnOf(t, "id").integer(row), i);
        EXPECT_EQ(columnOf(t, "x").real(row), i + .25);
        EXPECT_EQ(columnOf(t, "y").real(row), -i / 1000.0);
        EXPECT_EQ(columnOf(t, "name").text(row), "star " + std::to_string(i));
        EXPECT_EQ(columnOf(t, "seen").boolean(row), i % 2 == 1);
        EXPECT_EQ(columnOf(t, "day").time(row), 1798192800000000000 + (i % 10) * 1000000000LL);
        EXPECT_EQ(columnOf(t, "f").real(row), i * 5.0 + (i % 3 ? .5 : 0));
    }
#if !defined(__SANITIZE_THREAD__) && !defined(__SANITIZE_ADDRESS__)
    EXPECT_LT(took.count(), 20.0);
#endif
}

TEST(ReadText, SkippedLinesKeepTheirNumbers) {
    const std::string text = "Observatory\n\nx,y\n1,2\n3,bad\n5,6\n";
    std::vector<ImportNote> notes;
    const Table t = readText(text, inspectText(text, 2).format, &notes);
    EXPECT_EQ(t.columnNames(), (std::vector<std::string>{"x", "y"}));
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].lines, (Lines{5}));  // of the file
    EXPECT_EQ(notes[0].example, "bad");
}

// The caller chooses a column's type: what cannot be read as it is missing, and is reported
TEST(ReadText, AColumnsTypeIsTheCallersToChoose) {
    const std::string text = "id,mag,who,day,n\n007,1.5,a,2026-01-02,1\n008,9.31.2,b,x,2.5\n009,,c,2026-01-03,99999999999999999999\n";
    ReadOptions options;
    options.columns = {{ColumnType::Text, false}, {ColumnType::Real, false}, {std::nullopt, true}, {ColumnType::Time, false}, {ColumnType::Integer, false}};
    std::vector<ImportNote> notes;
    const auto t = readText(text, inspectText(text).format, options, &notes);
    ASSERT_TRUE(t);
    EXPECT_EQ(t->columnNames(), (std::vector<std::string>{"id", "mag", "day", "n"}));  // who is left out
    EXPECT_EQ(columnOf(*t, "id").text(0), "007");
    EXPECT_EQ(columnOf(*t, "mag").real(0), 1.5);
    EXPECT_TRUE(columnOf(*t, "mag").missing(1));
    EXPECT_TRUE(columnOf(*t, "mag").missing(2));
    EXPECT_TRUE(columnOf(*t, "day").missing(1));
    EXPECT_EQ(columnOf(*t, "n").integer(0), 1);
    EXPECT_EQ(columnOf(*t, "n").missingCount(), 2u);
    ASSERT_EQ(notes.size(), 3u);
    EXPECT_EQ(notes[0].kind, Kind::Unread);
    EXPECT_EQ(notes[0].column, "mag");
    EXPECT_EQ(notes[0].type, ColumnType::Real);
    EXPECT_EQ(notes[0].count, 1u);  // (an empty field is missing, not unread)
    EXPECT_EQ(notes[0].lines, (Lines{3}));
    EXPECT_EQ(notes[0].example, "9.31.2");
    EXPECT_EQ(notes[1].column, "day");
    EXPECT_EQ(notes[2].column, "n");
    EXPECT_EQ(notes[2].count, 2u);
    EXPECT_EQ(notes[2].lines, (Lines{3, 4}));
}

TEST(ReadText, ALongExampleIsCut) {
    std::string longText;
    for (int i = 0; i < 300; ++i) longText += "\xC3\xB1";
    std::vector<ImportNote> notes;
    read("x\n1\n2\n" + longText + "\n", &notes);
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].example, longText.substr(0, 200));
    notes.clear();
    read("x\n1\n2\na" + longText + "\n", &notes);
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].example, "a" + longText.substr(0, 198));  // whole characters
}

TEST(ReadText, TellsHowFarItIsAndStops) {
    std::string text = "x,y\n";
    for (int i = 0; i < 50000; ++i) text += std::to_string(i) + ",1.5\n";
    const TextFormat format = inspectText(text).format;
    std::vector<double> told;
    ReadOptions options;
    options.progress = [&](double done) { return told.push_back(done), true; };
    std::vector<ImportNote> notes;
    const auto t = readText(text, format, options, &notes);
    ASSERT_TRUE(t);
    EXPECT_EQ(t->rows(), 50000u);
    ASSERT_GT(told.size(), 10u);
    for (std::size_t i = 0; i < told.size(); ++i) {
        EXPECT_GE(told[i], i ? told[i - 1] : 0);
        EXPECT_LE(told[i], 1);
    }
    EXPECT_LT(told.front(), .2);
    EXPECT_GT(told.back(), .9);
    for (const std::size_t stopAt : {std::size_t(1), told.size()}) {  // while it finds out the types, and at the end
        std::size_t calls = 0;
        options.progress = [&](double) { return ++calls < stopAt; };
        EXPECT_FALSE(readText(text, format, options, &notes));
        EXPECT_EQ(calls, stopAt);
    }
}
