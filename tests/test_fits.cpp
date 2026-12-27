// FITS tables: the values that astropy reads (tools/oracle/make_fits_oracle.py), and files that it does not write.
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace calculate_plot;
using support::Json;

namespace {

const std::string kOracle = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/fits/";

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

Table read(const std::string& bytes, std::size_t which = 0, const ReadOptions& options = {}, std::vector<ImportNote>* notes = nullptr) {
    std::string error;
    std::vector<ImportNote> none;
    const auto out = readTableIn(bytes, which, options, notes ? notes : &none, &error);
    EXPECT_TRUE(out.has_value()) << error;
    return out.value_or(Table());
}
std::string refusal(const std::string& bytes) {
    std::string error, again;
    EXPECT_FALSE(tablesIn(bytes, {}, &error));
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(bytes, 0, {}, &none, &again));
    EXPECT_EQ(error, again);
    return error;
}

std::string column(const Table& t, const std::string& name) {
    const Column* c = t.column(name);
    if (!c) return "no such column";
    std::string out;
    for (std::size_t i = 0; i < c->size(); ++i) out += (i ? "|" : "") + (c->missing(i) ? "-" : valueText(*c, i));
    return out;
}

std::string blocks(std::string s, char fill) {
    s.resize((s.size() + 2879) / 2880 * 2880, fill);
    return s;
}
std::string header(const std::vector<std::string>& cards) {
    std::string out;
    for (std::string c : cards) c.resize(80, ' '), out += c;
    return blocks(out + "END", ' ');
}
const std::string kPrimary = header({"SIMPLE  =                    T", "BITPIX  =                    8", "NAXIS   =                    0"});
// A file with a table of these rows; the columns' cards are given
std::string file(const std::vector<std::string>& cards, const std::vector<std::string>& rows, const std::string& kind = "BINTABLE") {
    std::vector<std::string> all = {"XTENSION= '" + kind + "'", "BITPIX  = 8", "NAXIS   = 2", "NAXIS1  = " + std::to_string(rows.empty() ? 0 : rows[0].size()), "NAXIS2  = " + std::to_string(rows.size()), "PCOUNT  = 0", "GCOUNT  = 1"};
    all.insert(all.end(), cards.begin(), cards.end());
    std::string data;
    for (const std::string& row : rows) data += row;
    return kPrimary + header(all) + blocks(data, '\0');
}
std::string bytes(std::initializer_list<int> values) {
    std::string out;
    for (const int v : values) out += char(v);
    return out;
}

}  // namespace

TEST(Fits, WhatAstropyReads) {
    support::JsonError wrong;
    const auto all = support::parseJson(readFile(kOracle + "fits.json"), &wrong);
    ASSERT_TRUE(all);
    for (const char* name : {"binary", "text"}) {
        const std::string content = readFile(kOracle + name + ".fits");
        ASSERT_TRUE(holdsTables(content));
        std::string error;
        const auto tables = tablesIn(content, {}, &error);
        ASSERT_TRUE(tables) << error;
        const std::vector<Json>& want = all->find(name)->items();
        ASSERT_EQ(tables->size(), want.size());
        for (std::size_t k = 0; k < want.size(); ++k) {
            const Table t = read(content, k);
            EXPECT_EQ(t.name, want[k].find("name")->asString());
            EXPECT_EQ((*tables)[k].name, t.name);
            EXPECT_EQ((*tables)[k].more, t.rows() > 200);
            EXPECT_EQ((*tables)[k].sample.rows(), std::min<std::size_t>(200, t.rows()));
            EXPECT_EQ((*tables)[k].sample.columnNames(), t.columnNames());
            const std::vector<Json>& columns = want[k].find("columns")->items();
            ASSERT_EQ(t.columnNames().size(), columns.size());
            for (std::size_t c = 0; c < columns.size(); ++c) {
                const std::string columnName = columns[c].find("name")->asString();
                ASSERT_EQ(t.columnNames()[c], columnName);
                const Column& got = *t.column(columnName);
                EXPECT_EQ(got.unit, columns[c].find("unit")->asString());
                const std::vector<Json>& values = columns[c].find("values")->items();
                ASSERT_EQ(got.size(), values.size());
                for (std::size_t r = 0; r < values.size(); ++r) {
                    const Json& v = values[r];
                    const std::string where = columnName + " " + std::to_string(r);
                    if (got.missing(r)) {  // an empty text, and the number that stands for none, which astropy gives
                        EXPECT_TRUE(v.isString() ? v.asString().empty() : columnName == "short" && v.find("integer")->asString() == "-32768") << where;
                        continue;
                    }
                    if (v.isString()) EXPECT_EQ(got.text(r), v.asString()) << where;
                    else if (v.isBool()) EXPECT_EQ(got.boolean(r), v.asBool()) << where;
                    else if (const Json* integer = v.find("integer")) EXPECT_EQ(std::to_string(got.integer(r)), integer->asString()) << where;
                    else {
                        const double real = std::strtod(v.find("real")->asString().c_str(), nullptr), have = got.type() == ColumnType::Integer ? double(got.integer(r)) : got.real(r);
                        EXPECT_TRUE((std::isnan(real) && std::isnan(have)) || (real == have && std::signbit(real) == std::signbit(have))) << where << " " << have << " " << real;
                    }
                }
            }
        }
    }
}

TEST(Fits, TheHeaderIsInTheParameters) {
    std::vector<ImportNote> notes;
    const Table t = read(readFile(kOracle + "binary.fits"), 0, {}, &notes);
    const std::vector<Parameter> want = {{"EPOCH", "2016.0", "yr", "of the positions"}, {"OBSERVER", "O'Neil & co", "", "who it was"}, {"LONGTEXT", std::string(150, 'x') + " & end", "", ""},
                                         {"GOOD", "True", "", ""}, {"long key word", "7", "", "of a convention"}, {"COMMENT", "first", "", ""}, {"COMMENT", "second", "", ""}, {"HISTORY", "made here", "", ""}};
    ASSERT_EQ(t.parameters.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) {
        EXPECT_EQ(t.parameters[i].name, want[i].name);
        EXPECT_EQ(t.parameters[i].value, want[i].value);
        EXPECT_EQ(t.parameters[i].unit, want[i].unit);
        EXPECT_EQ(t.parameters[i].description, want[i].description);
    }
    EXPECT_EQ(t.column("float")->description, "peak flux density");
    ASSERT_EQ(notes.size(), 2u);  // what no column can hold
    for (const ImportNote& n : notes) EXPECT_EQ(n.kind, ImportNote::Kind::LeftOut);
    EXPECT_EQ(notes[0].column, "complex");
    EXPECT_EQ(notes[0].example, "C");
    EXPECT_EQ(notes[1].column, "variable");
}

TEST(Fits, WhatStandsForNothing) {
    std::vector<ImportNote> notes;
    const Table t = read(file({"TFIELDS = 3", "TTYPE1  = 'ok'", "TFORM1  = 'L'", "TFORM2  = 'B'", "TNULL2  = 7", "TTYPE3  = 'ok'", "TFORM3  = '3A'"},
                              {bytes({'T', 7, 'a', 0, 'b'}), bytes({0, 8, ' ', ' ', ' '}), bytes({'F', 9, ' ', 'c', ' '})}), 0, {}, &notes);
    EXPECT_EQ(t.columnNames(), (std::vector<std::string>{"ok", "column 2", "ok_2"}));
    EXPECT_EQ(column(t, "ok"), "True|-|False");
    EXPECT_EQ(column(t, "column 2"), "-|8|9");
    EXPECT_EQ(column(t, "ok_2"), "a|-| c");
    EXPECT_TRUE(notes.empty());
    const Table text = read(file({"TFIELDS = 2", "TFORM1  = 'I3'", "TBCOL1  = 1", "TNULL1  = '***'", "TFORM2  = 'F5.1'", "TBCOL2  = 4"}, {"***1.5D1", "  x     ", " 12 -0.5"}, "TABLE"), 0, {}, &notes);
    EXPECT_EQ(column(text, "column 1"), "-|-|12");
    EXPECT_EQ(column(text, "column 2"), "15.0|-|-0.5");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].example, "x");
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{2});
}

// Scaled numbers go another way than the plain ones, and bits are packed eight to a byte
TEST(Fits, ScaledNumbersThatStandForNothingAndWholeBytesOfBits) {
    const Table t = read(file({"TFIELDS = 4", "TFORM1  = 'I'", "TSCAL1  = 0.5", "TNULL1  = 7", "TFORM2  = '8X'", "TFORM3  = '9X'", "TFORM4  = 'B'", "TTYPE4  = 'last'"},
                              {bytes({0, 7, 1, 2, 3, 5}), bytes({0, 8, 1, 2, 3, 6}), bytes({0, 0, 1, 2, 3, 7})}));
    EXPECT_EQ(column(t, "column 1"), "-|4.0|0.0");
    EXPECT_EQ(column(t, "last"), "5|6|7");
}

TEST(Fits, WholeNumbersOf64BitsWithoutSign) {
    const std::vector<std::string> cards = {"TFIELDS = 1", "TFORM1  = 'K'", "TZERO1  = 9223372036854775808"};
    std::vector<ImportNote> notes;
    EXPECT_EQ(column(read(file(cards, {bytes({0x80, 0, 0, 0, 0, 0, 0, 5}), bytes({0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF})}), 0, {}, &notes), "column 1"), "5|9223372036854775807");
    EXPECT_TRUE(notes.empty());
    const Table t = read(file(cards, {bytes({0x80, 0, 0, 0, 0, 0, 0, 5}), bytes({0, 0, 0, 0, 0, 0, 0, 0})}), 0, {}, &notes);
    EXPECT_EQ(column(t, "column 1"), "5.0|9.223372036854776e+18");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::RoundedIntegers);
    EXPECT_EQ(notes[0].example, "9223372036854775808");
}

TEST(Fits, AsTheCallerWantsIt) {
    const std::string content = readFile(kOracle + "binary.fits");
    ReadOptions options;
    options.columns = {{ColumnType::Text, false}, {std::nullopt, true}, {ColumnType::Boolean, false}};
    std::vector<ImportNote> notes;
    const Table t = read(content, 0, options, &notes);
    EXPECT_EQ(t.column("flag")->type(), ColumnType::Text);
    EXPECT_EQ(t.column("byte"), nullptr);
    EXPECT_EQ(t.column("signed byte")->type(), ColumnType::Boolean);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].column, "signed byte");
    std::vector<std::string> rows(200000, bytes({0, 1}));
    int calls = 0;
    ReadOptions watched;
    watched.progress = [&](double done) { return ++calls, done > 0 && done <= 1; };
    const std::string many = file({"TFIELDS = 2", "TFORM1  = 'B'", "TFORM2  = 'B'"}, rows);
    EXPECT_EQ(read(many, 0, watched).rows(), 200000u);
    EXPECT_EQ(calls, 6);
    watched.progress = [](double) { return false; };
    std::string error = "x";
    EXPECT_FALSE(readTableIn(many, 0, watched, &notes, &error));
    EXPECT_EQ(error, "");
}

TEST(Fits, WhatIsWrongIsRefused) {
    const std::vector<std::string> one = {"TFIELDS = 1", "TFORM1  = 'J'"}, row = {bytes({0, 0, 0, 5})};
    const std::string good = file(one, row);
    EXPECT_EQ(column(read(good), "column 1"), "5");
    EXPECT_EQ(column(read(good + "something after"), "column 1"), "5");
    EXPECT_EQ(column(read(good.substr(0, good.size() - 2870)), "column 1"), "5");  // without what fills the last block
    EXPECT_EQ(refusal(kPrimary), "this file has no tables, only images or headers");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 2878)).substr(0, 23), "this file is cut short:");
    EXPECT_EQ(refusal(good.substr(0, 3000)), "this file is cut short: a header has no end");
    EXPECT_EQ(refusal(file({"TFIELDS = 1", "TFORM1  = 'Z'"}, row)), "this file is damaged: column 1 of a table has no format that is one: 'Z'");
    EXPECT_EQ(refusal(file({"TFIELDS = 1", "TFORM1  = '99999999999J'"}, row)).substr(0, 21), "this file is damaged:");
    EXPECT_EQ(refusal(file({"TFIELDS = 1", "TFORM1  = '2J'"}, row)), "this file is damaged: the columns of a table do not fit in its rows");
    EXPECT_EQ(refusal(file({"TFIELDS = -1"}, row)), "this file is damaged: a table's header is not complete");
    EXPECT_EQ(refusal(file({"TFIELDS = 1", "TFORM1  = 'I9'", "TBCOL1  = 1"}, row, "TABLE")).substr(0, 21), "this file is damaged:");
    for (const char* from : {"0", "5", "9223372036854775807"})  // (columns of a text table that begin outside its rows)
        EXPECT_EQ(refusal(file({"TFIELDS = 1", "TFORM1  = 'I3'", std::string("TBCOL1  = ") + from}, row, "TABLE")).substr(0, 21), "this file is damaged:") << from;
    // lengths that no file has
    for (const char* rows : {"9223372036854775807", "4611686018427387904", "-1"}) {
        std::string huge = good;
        const std::size_t at = huge.find("NAXIS2  = 1");
        huge.replace(at + 10, 20, std::string(rows) + std::string(20 - std::string(rows).size(), ' '));
        EXPECT_FALSE(refusal(huge).empty()) << rows;
    }
}
