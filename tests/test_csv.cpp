// The splitting of CSV text into rows and fields, against Python's csv module (tests/oracle/csv.json, written by
// tools/oracle/make_csv_oracle.py).
#include "support/json.hpp"
#include "tables/csv.hpp"

#include <gtest/gtest.h>

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using calculate_plot::tables::CsvReader;
using Rows = std::vector<std::vector<std::string>>;

namespace {

Rows read(CsvReader& reader) {
    Rows rows;
    std::vector<std::string_view> fields;
    while (reader.nextRow(&fields)) rows.emplace_back(fields.begin(), fields.end());
    return rows;
}

}  // namespace

TEST(Csv, SplitsAsPythonsCsvModule) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/csv.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    calculate_plot::support::JsonError error;
    const auto oracle = calculate_plot::support::parseJson(text.str(), &error);
    ASSERT_TRUE(oracle.has_value()) << error.message;
    ASSERT_GT(oracle->items().size(), 3000u);
    for (const auto& c : oracle->items()) {
        const std::string source = c.find("text")->asString(), quote = c.find("quote")->asString();
        Rows expected;
        for (const auto& row : c.find("rows")->items()) {
            expected.emplace_back();
            for (const auto& field : row.items()) expected.back().push_back(field.asString());
        }
        CsvReader reader(source, c.find("delimiter")->asString()[0], quote.empty() ? '\0' : quote[0]);
        EXPECT_EQ(read(reader), expected) << testing::PrintToString(source);
    }
}

// The delimiter ' ' stands for any run of spaces and tabs, also around the row
TEST(Csv, ColumnsAlignedWithSpaces) {
    CsvReader reader("  x   y\n 1.0\t 2.0  \n\n   \n\"a b\"  3", ' ', '"');
    EXPECT_EQ(read(reader), (Rows{{"x", "y"}, {"1.0", "2.0"}, {}, {}, {"a b", "3"}}));
}

TEST(Csv, SkipsCommentLinesAndKeepsTheLastBeforeARow) {
    CsvReader reader("# one\r\n# two\r\na,#b\n#three\n\nc\n# end", ',', '"', "#");
    std::vector<std::string_view> fields;
    ASSERT_TRUE(reader.nextRow(&fields));
    EXPECT_EQ(fields, (std::vector<std::string_view>{"a", "#b"}));
    EXPECT_EQ(reader.commentBefore(), "# two");
    EXPECT_EQ(reader.line(), 3u);
    ASSERT_TRUE(reader.nextRow(&fields));  // the empty line
    EXPECT_EQ(reader.commentBefore(), "#three");
    ASSERT_TRUE(reader.nextRow(&fields));
    EXPECT_EQ(fields, (std::vector<std::string_view>{"c"}));
    EXPECT_EQ(reader.commentBefore(), "");
    EXPECT_FALSE(reader.nextRow(&fields));
}

// Nothing is read beyond the text given, here a quote just after it
TEST(Csv, StopsAtTheEndOfTheText) {
    CsvReader reader(std::string_view("a,\"b\"").substr(0, 2), ',', '"');
    EXPECT_EQ(read(reader), (Rows{{"a", ""}}));
    EXPECT_EQ(reader.unclosedQuoteLine(), 0u);
}

// Where a row begins, to name it in a message: line breaks inside quotes count as lines
TEST(Csv, KnowsTheLineEachRowBeginsAt) {
    CsvReader reader("a\r\n\"b\nb\rb\"\nc\n\nd", ',', '"');
    std::vector<std::string_view> fields;
    std::vector<std::size_t> lines;
    while (reader.nextRow(&fields)) lines.push_back(reader.line());
    EXPECT_EQ(lines, (std::vector<std::size_t>{1, 2, 5, 6, 7}));
}

TEST(Csv, SaysWhereAQuoteWasNeverClosed) {
    CsvReader closed("a\n\"b\"\"\"", ',', '"'), open("a\nx,\"b\nc,d\n", ',', '"'), doubled("\"b\"\"", ',', '"');
    EXPECT_EQ(read(closed), (Rows{{"a"}, {"b\""}}));
    EXPECT_EQ(closed.unclosedQuoteLine(), 0u);
    EXPECT_EQ(read(open), (Rows{{"a"}, {"x", "b\nc,d\n"}}));
    EXPECT_EQ(open.unclosedQuoteLine(), 2u);
    EXPECT_EQ(read(doubled), (Rows{{"b\""}}));
    EXPECT_EQ(doubled.unclosedQuoteLine(), 1u);
}
