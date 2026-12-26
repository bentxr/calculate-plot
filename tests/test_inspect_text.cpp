// What inspectText finds out about files as spreadsheets, instruments and people write them.
#include "calculate-plot/tables.hpp"
#include "tables/text_file.hpp"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace calculate_plot;
using Names = std::vector<std::string>;
using Types = std::vector<ColumnType>;
using Encoding = TextFormat::Encoding;
constexpr ColumnType I = ColumnType::Integer, R = ColumnType::Real, B = ColumnType::Boolean, S = ColumnType::Text, T = ColumnType::Time;

TEST(InspectText, APlainCsv) {
    const auto p = inspectText("name,n,flux,seen,day\nVega,1,0.5,true,2026-12-25\nM31,2,3,false,2026-12-26\n");
    EXPECT_EQ(p.format.delimiter, ',');
    EXPECT_EQ(p.format.encoding, Encoding::Utf8);
    EXPECT_TRUE(p.format.header);
    EXPECT_FALSE(p.headerAssumed);
    EXPECT_EQ(p.names, (Names{"name", "n", "flux", "seen", "day"}));
    EXPECT_EQ(p.types, (Types{S, I, R, B, T}));
    EXPECT_EQ(p.rows, (std::vector<Names>{{"Vega", "1", "0.5", "true", "2026-12-25"}, {"M31", "2", "3", "false", "2026-12-26"}}));
}

TEST(InspectText, TheDelimiter) {
    EXPECT_EQ(inspectText("a\tb\n1\t2\n").format.delimiter, '\t');
    EXPECT_EQ(inspectText("a|b\n1|2\n").format.delimiter, '|');
    EXPECT_EQ(inspectText("a;b\n1;2\n").format.delimiter, ';');
    EXPECT_EQ(inspectText("  x   y\n 1.0  2.0\n 10.5 3.25\n").format.delimiter, ' ');
    // a delimiter inside quotes or text does not count
    EXPECT_EQ(inspectText("name;v\n\"a,b\";1\n\"c,d\";2\n").format.delimiter, ';');
    EXPECT_EQ(inspectText("place,v\nNew York,1\nRome,2\n").format.delimiter, ',');
    // one column: numbers, or texts with spaces in them
    EXPECT_EQ(inspectText("flux\n1.5\n2.5\n").names, (Names{"flux"}));
    EXPECT_EQ(inspectText("who\nAda Lovelace\nEmmy Noether\n").names, (Names{"who"}));
    // a row cut short does not hide it
    EXPECT_EQ(inspectText("a,b,c\n1,2,3\n4,5\n6,7,8\n9,10,11\n12,13,14\n").format.delimiter, ',');
}

TEST(InspectText, ADecimalComma) {
    const auto p = inspectText("x;y\n1,5;2\n3,25;4\n");
    EXPECT_EQ(p.format.delimiter, ';');
    EXPECT_EQ(p.format.decimalMark, ',');
    EXPECT_EQ(p.types, (Types{R, I}));
    EXPECT_EQ(inspectText("x\ty\n1,5\t2\n").format.decimalMark, ',');
    EXPECT_EQ(inspectText("x;y\n1.5;2\n").format.decimalMark, '.');
    // aligned with spaces: the comma does not part the columns, though each row has as many
    const auto q = inspectText("# x y\n1,5 2\n2,5 -9\n");
    EXPECT_EQ(q.format.delimiter, ' ');
    EXPECT_EQ(q.format.decimalMark, ',');
    EXPECT_EQ(q.names, (Names{"x", "y"}));
    EXPECT_EQ(inspectText("1,5 m\n2,7 m\n").format.delimiter, ',');
    EXPECT_EQ(inspectText("x;y\n1;2\n").format.decimalMark, '.');
}

TEST(InspectText, TheHeader) {
    const auto none = inspectText("1,2\n3,4\n");
    EXPECT_FALSE(none.format.header);
    EXPECT_EQ(none.names, (Names{"column 1", "column 2"}));
    EXPECT_EQ(none.rows.size(), 2u);
    // texts over texts: taken as a header, and said
    const auto texts = inspectText("name,kind\nVega,star\n");
    EXPECT_TRUE(texts.format.header);
    EXPECT_TRUE(texts.headerAssumed);
    // a missing value in the first row is no name
    EXPECT_FALSE(inspectText("1,NA\n3,4\n5,6\n").format.header);
    EXPECT_FALSE(inspectText("1,\n3,4\n5,6\n").format.header);
    // names that are numbers beside one that is not
    EXPECT_EQ(inspectText("t,2019,2020\n0,1,2\n1,3,4\n").names, (Names{"t", "2019", "2020"}));
    // a lone line
    EXPECT_TRUE(inspectText("a,b\n").format.header);
    EXPECT_FALSE(inspectText("1,2\n").format.header);
}

TEST(InspectText, NamesAreMadeUnique) {
    EXPECT_EQ(inspectText("x,,x, y ,x_2\n1,2,3,4,5\n").names, (Names{"x", "column 2", "x_3", "y", "x_2"}));
    // a row longer than the header has its values in columns of their own
    EXPECT_EQ(inspectText("a,b\n1,2,3\n4,5,6\n").names, (Names{"a", "b", "column 3"}));
}

TEST(InspectText, CommentsAndAHeaderInOne) {
    const auto p = inspectText("# Observed at night\n# ra dec  mag\n 1.5  2.5 3\n 4.5 5.5 6\n");
    EXPECT_EQ(p.format.comment, "#");
    EXPECT_EQ(p.format.delimiter, ' ');
    EXPECT_TRUE(p.format.header);
    EXPECT_EQ(p.names, (Names{"ra", "dec", "mag"}));
    EXPECT_EQ(p.rows.size(), 2u);
    // a comment that is not the names
    const auto q = inspectText("# made by hand\nx,y\n1,2\n");
    EXPECT_EQ(q.names, (Names{"x", "y"}));
    // a # further down is data
    EXPECT_EQ(inspectText("id,v\n#1,2\n#2,3\n").format.comment, "");
}

TEST(InspectText, Encodings) {
    const std::string utf8 = "n\xC3\xB1,b\n1,2\n";
    EXPECT_EQ(inspectText(utf8).names[0], "n\xC3\xB1");
    EXPECT_EQ(inspectText("\xEF\xBB\xBF" + utf8).names[0], "n\xC3\xB1");
    const auto windows = inspectText("\x93n\xF1\x94,b\n1,2\n");
    EXPECT_EQ(windows.format.encoding, Encoding::Windows1252);
    EXPECT_EQ(windows.names[0], "\xE2\x80\x9Cn\xC3\xB1\xE2\x80\x9D");
    // UTF-16 with its byte order mark; U+1D49C takes two units
    const std::string little("\xFF\xFE" "a\0,\0\x35\xD8\x9C\xDC\n\0" "1\0,\0" "2\0", 18), big("\xFE\xFF\0a\0,\xD8\x35\xDC\x9C\0\n\0" "1\0,\0" "2", 18);
    EXPECT_EQ(inspectText(little).format.encoding, Encoding::Utf16LittleEndian);
    EXPECT_EQ(inspectText(little).names, (Names{"a", "\xF0\x9D\x92\x9C"}));
    EXPECT_EQ(inspectText(big).format.encoding, Encoding::Utf16BigEndian);
    EXPECT_EQ(inspectText(big).names, (Names{"a", "\xF0\x9D\x92\x9C"}));
}

// UTF-8 is what the characters are written as, and nothing else: counted, the well formed sequences are as many as the characters
TEST(InspectText, WhatIsUtf8) {
    const auto encoded = [](unsigned c) {
        if (c < 0x800) return std::string{char(0xC0 | c >> 6), char(0x80 | (c & 63))};
        if (c < 0x10000) return std::string{char(0xE0 | c >> 12), char(0x80 | (c >> 6 & 63)), char(0x80 | (c & 63))};
        return std::string{char(0xF0 | c >> 18), char(0x80 | (c >> 12 & 63)), char(0x80 | (c >> 6 & 63)), char(0x80 | (c & 63))};
    };
    int refused = 0;
    for (unsigned c = 0x80; c < 0x110000; ++c)
        if (c < 0xD800 || c > 0xDFFF) refused += !tables::isUtf8(encoded(c));
    EXPECT_EQ(refused, 0);
    int two = 0, three = 0, four = 0;
    for (unsigned a = 0x80; a < 0x100; ++a)
        for (unsigned b = 0; b < 0x100; ++b) {
            two += tables::isUtf8(std::string{char(a), char(b)});
            for (const unsigned c : {0x00, 0x7F, 0x80, 0xBF, 0xC0, 0xFF}) {
                three += a >= 0xE0 && tables::isUtf8(std::string{char(a), char(b), char(c)});
                for (const unsigned d : {0x7F, 0x80, 0xBF, 0xC0}) four += a >= 0xF0 && tables::isUtf8(std::string{char(a), char(b), char(c), char(d)});
            }
        }
    EXPECT_EQ(two, 0x800 - 0x80);
    EXPECT_EQ(three, (0x10000 - 0x800 - 0x800) / 64 * 2);  // (two of each 64 last bytes were tried)
    EXPECT_EQ(four, 0x100000 / 4096 * 4);
}

TEST(InspectText, DecodedCharacters) {
    std::string storage;
    EXPECT_EQ(tables::decoded("\x80 \x9F \xA0 \x7F", Encoding::Windows1252, &storage), "\u20ac \u0178 \u00a0 \x7F");
    // the first and the last character of two units; halves alone; an odd byte
    const std::string units("\xFE\xFF\xD8\x00\xDC\x00\xDB\xFF\xDF\xFF\xD8\x00\0a\xDC\x00\0", 17);
    EXPECT_EQ(tables::decoded(units, Encoding::Utf16BigEndian, &storage), "\U00010000\U0010FFFF\uFFFDa\uFFFD\uFFFD");
}

TEST(InspectText, MissingValuesDoNotDecideAType) {
    const auto p = inspectText("a,b,c,d\n1,NA,-,\n,2.5,x,\nnull,?,y,\n");
    EXPECT_EQ(p.types, (Types{I, R, S, S}));
}

TEST(InspectText, NothingToRead) {
    for (const char* text : {"", "\n\n", "# only a comment\n"}) {
        const auto p = inspectText(text);
        EXPECT_TRUE(p.names.empty()) << text;
        EXPECT_TRUE(p.rows.empty()) << text;
    }
}

TEST(InspectText, ShowsTheFirst200Rows) {
    std::string text = "x\n";
    for (int i = 0; i < 1000; ++i) text += std::to_string(i) + "\n";
    const auto p = inspectText(text);
    ASSERT_EQ(p.rows.size(), 200u);
    EXPECT_EQ(p.rows[199][0], "199");
}

// Of a long file only the beginning is looked at, whose last row is perhaps not whole
TEST(InspectText, LongFiles) {
    std::string many = "x,y\n";
    for (int i = 0; i < 400000; ++i) many += std::to_string(i) + ",1\n";
    ASSERT_GT(many.size(), std::size_t(1) << 20);
    EXPECT_EQ(inspectText(many).rows.size(), 200u);
    // three rows in just as many bytes as are looked at, and in one more
    std::string whole = "x,y\n1," + std::string(1000, 'a') + "\n2,";
    whole += std::string((std::size_t(1) << 20) - whole.size(), 'b');
    EXPECT_EQ(inspectText(whole).rows.size(), 2u);
    EXPECT_EQ(inspectText(whole + "b").rows.size(), 1u);
}

// Lines at the start that are neither data nor comments, as instruments write: the caller says how many
TEST(InspectText, LinesToSkip) {
    const std::string text = "Observatory; night 3\r\nweather, good\r\n# t x\r\n1 2.5\r\n2 3.5\r\n";
    const auto p = inspectText(text, 2);
    EXPECT_EQ(p.format.skipLines, 2u);
    EXPECT_EQ(p.format.delimiter, ' ');
    EXPECT_EQ(p.format.comment, "#");
    EXPECT_EQ(p.names, (Names{"t", "x"}));
    EXPECT_EQ(p.types, (Types{I, R}));
    EXPECT_EQ(inspectText(text, 0).format.skipLines, 0u);
    EXPECT_TRUE(inspectText(text, 5).rows.empty());
    EXPECT_TRUE(inspectText(text, 500).names.empty());
    EXPECT_EQ(inspectText("one\rtwo\ra,b\r1,2\r", 2).names, (Names{"a", "b"}));  // every kind of line end
    EXPECT_EQ(inspectText("\n\na,b\n1,2\n", 2).names, (Names{"a", "b"}));
}

// The rows as a format chosen by the caller reads them
TEST(PreviewText, FollowsTheFormat) {
    const std::string text = "a;b\n1,5;x\n2,5;NA\n";
    TextFormat f = inspectText(text).format;
    const auto same = previewText(text, f);
    EXPECT_EQ(same.names, inspectText(text).names);
    EXPECT_EQ(same.types, inspectText(text).types);
    EXPECT_EQ(same.rows, inspectText(text).rows);
    f.decimalMark = '.';
    EXPECT_EQ(previewText(text, f).types, (Types{S, S}));
    f.header = false;
    const auto p = previewText(text, f);
    EXPECT_EQ(p.names, (Names{"column 1", "column 2"}));
    ASSERT_EQ(p.rows.size(), 3u);
    EXPECT_EQ(p.rows[0], (Names{"a", "b"}));
    EXPECT_FALSE(p.format.header);
    f.delimiter = ',';
    EXPECT_EQ(previewText(text, f).rows[1], (Names{"1", "5;x"}));
    f.skipLines = 2;
    EXPECT_EQ(previewText(text, f).rows, (std::vector<Names>{{"2", "5;NA"}}));
    TextFormat commented;
    commented.comment = "#", commented.headerInComment = true;
    EXPECT_EQ(previewText("# u,v\n1,2\n", commented).names, (Names{"u", "v"}));
    EXPECT_TRUE(previewText("", TextFormat()).rows.empty());
    std::string longer = "n\n";
    for (int i = 0; i < 300; ++i) longer += std::to_string(i) + "\n";
    EXPECT_EQ(previewText(longer, inspectText(longer).format).rows.size(), 200u);
}
