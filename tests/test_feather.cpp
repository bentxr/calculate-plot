// Feather and Arrow files: the values that pyarrow wrote in them (tools/oracle/make_feather_oracle.py), and files that are wrong.
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "tables/flatbuffer.hpp"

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

std::string readFile(const std::string& name) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/" + name, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}
Json oracle() {
    support::JsonError wrong;
    auto all = support::parseJson(readFile("feather/feather.json"), &wrong);
    EXPECT_TRUE(all);
    return all ? std::move(*all) : Json();
}
Table read(const std::string& bytes, const ReadOptions& options = {}, std::vector<ImportNote>* notes = nullptr) {
    std::string error;
    std::vector<ImportNote> none;
    const auto out = readTableIn(bytes, 0, options, notes ? notes : &none, &error);
    EXPECT_TRUE(out.has_value()) << error;
    return out.value_or(Table());
}
std::string refusal(const std::string& bytes) {
    std::string error;
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(bytes, 0, {}, &none, &error));
    return error;
}

void expectColumns(const Table& t, const std::vector<Json>& want) {
    ASSERT_EQ(t.columnNames().size(), want.size());
    for (std::size_t c = 0; c < want.size(); ++c) {
        const std::string columnName = want[c].find("name")->asString();
        ASSERT_EQ(t.columnNames()[c], columnName);
        const Column& got = *t.column(columnName);
        const std::vector<Json>& values = want[c].find("values")->items();
        ASSERT_EQ(got.size(), values.size()) << columnName;
        for (std::size_t r = 0; r < values.size(); ++r) {
            const Json& v = values[r];
            const std::string where = columnName + " " + std::to_string(r);
            ASSERT_EQ(got.missing(r), v.isNull()) << where;
            if (v.isNull()) continue;
            if (v.isString()) EXPECT_EQ(got.text(r), v.asString()) << where;
            else if (v.isBool()) EXPECT_EQ(got.boolean(r), v.asBool()) << where;
            else if (const Json* integer = v.find("integer")) EXPECT_EQ(std::to_string(got.integer(r)), integer->asString()) << where;
            else if (const Json* time = v.find("time")) EXPECT_EQ(std::to_string(got.time(r)), time->asString()) << where;
            else {
                const double real = std::strtod(v.find("real")->asString().c_str(), nullptr);
                EXPECT_TRUE((std::isnan(real) && std::isnan(got.real(r))) || (real == got.real(r) && std::signbit(real) == std::signbit(got.real(r)))) << where << " " << got.real(r) << " " << real;
            }
        }
    }
}

}  // namespace

TEST(Feather, WhatPyarrowWrites) {
    const Json all = oracle();
    for (const char* name : {"uncompressed", "lz4", "zstd"}) {
        SCOPED_TRACE(name);
        const std::string content = readFile(std::string("feather/") + name + ".feather");
        ASSERT_TRUE(holdsTables(content));
        std::vector<ImportNote> notes;
        const Table t = read(content, {}, &notes);
        expectColumns(t, all.find("columns")->items());
        const std::vector<Json>& out = all.find("left out")->items();
        ASSERT_EQ(notes.size(), out.size());
        for (std::size_t i = 0; i < out.size(); ++i) {
            EXPECT_EQ(notes[i].kind, ImportNote::Kind::LeftOut);
            EXPECT_EQ(notes[i].column, out[i].asString());
            EXPECT_EQ(notes[i].count, 60u);
        }
        EXPECT_EQ(t.column("double")->unit, "mJy");
        EXPECT_EQ(t.column("double")->description, "peak flux");
        EXPECT_EQ(t.column("duration")->unit, "s");
        ASSERT_EQ(t.parameters.size(), 1u);
        EXPECT_TRUE(t.parameters[0] == (Parameter{"telescope", "of 2 m", "", ""}));
    }
}

TEST(Feather, TheFirstVersion) {
    const std::string content = readFile("feather/first.feather");
    ASSERT_TRUE(holdsTables(content));
    std::vector<ImportNote> notes;
    expectColumns(read(content, {}, &notes), oracle().find("first")->items());
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].column, "binary");
}

TEST(Feather, ADictionaryThatGrows) {
    const Table t = read(readFile("feather/growing.arrow"));
    const Column& word = *t.column("word");
    ASSERT_EQ(word.size(), 5u);
    std::string all;
    for (std::size_t i = 0; i < 5; ++i) all += word.text(i);
    EXPECT_EQ(all, "ababc");
}

TEST(Feather, WithChoicesAndProgress) {
    for (const char* name : {"feather/zstd.feather", "feather/first.feather"}) {
        SCOPED_TRACE(name);
        const std::string content = readFile(name);
        const std::size_t columns = read(content).columnNames().size();
        ReadOptions options;
        options.columns.resize(3);
        options.columns[0].skip = true;
        options.columns[2].type = ColumnType::Real;
        double last = 0;
        options.progress = [&](double done) {
            EXPECT_GE(done, last);
            last = done;
            return true;
        };
        const Table t = read(content, options);
        EXPECT_EQ(t.columnNames().size(), columns - 1);
        EXPECT_EQ(t.column("int16")->type(), ColumnType::Real);
        EXPECT_EQ(last, 1);
        options.progress = [](double) { return false; };
        std::vector<ImportNote> none;
        std::string error = "?";
        EXPECT_FALSE(readTableIn(content, 0, options, &none, &error));
        EXPECT_EQ(error, "");
        EXPECT_FALSE(readTableIn(content, 1, {}, &none, &error));
        EXPECT_EQ(error, "the file has no such table");
        const auto listed = tablesIn(content, {}, &error);
        ASSERT_TRUE(listed) << error;
        ASSERT_EQ(listed->size(), 1u);
        EXPECT_FALSE((*listed)[0].more);
        EXPECT_EQ((*listed)[0].sample.rows(), 60u);
    }
}

TEST(Feather, WhatIsRefused) {
    const std::string good = readFile("feather/uncompressed.feather"), first = readFile("feather/first.feather");
    EXPECT_EQ(refusal("ARROW1"), "this Feather or Arrow file is cut short: it has no end");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 1)), "this Feather or Arrow file is cut short: it has no end");
    std::string other = good;
    other.replace(good.size() - 10, 4, "\xFF\xFF\xFF\x7F");
    EXPECT_EQ(refusal(other), "this Feather or Arrow file is damaged: its description is not whole");
    other.replace(good.size() - 10, 4, std::string("\x10\0\0\0", 4));
    EXPECT_EQ(refusal(other), "this Feather or Arrow file is damaged: its description cannot be read");
    other = good;
    other.replace(8, good.size() / 2, std::string(good.size() / 2, '\x7F'));
    EXPECT_EQ(refusal(other), "this Feather or Arrow file is damaged, or cut short: its parts are not in it");
    EXPECT_EQ(refusal(first.substr(0, first.size() - 1)), "this Feather file is damaged, or cut short: it has no end");
    other = first;
    other.replace(first.size() - 8, 4, "\xFF\xFF\xFF\x7F");
    EXPECT_EQ(refusal(other), "this Feather file is damaged, or cut short: its description is not whole");
}

// Whole numbers of 7 bits, which there are none of, also as the places in a dictionary
TEST(Feather, NumbersOfOtherSizes) {
    const std::string good = readFile("feather/growing.arrow"), eight("\x08\0\0\0", 4);
    int refused = 0;
    for (std::size_t at = good.size() - 10; at > good.size() / 2; --at) {
        if (good.compare(at, 4, eight) != 0) continue;
        std::string other = good, error;
        other[at] = 7;
        std::vector<ImportNote> notes;
        const auto t = readTableIn(other, 0, {}, &notes, &error);
        if (!t) refused += error == "this Feather or Arrow file is damaged: its description cannot be read";
        std::string words;
        for (std::size_t i = 0; t && t->column("word") && i < t->rows(); ++i) words += t->column("word")->text(i);
        EXPECT_NE(words, "aaaaa") << at;  // (every place read as 0)
    }
    EXPECT_GE(refused, 1);
}

// The units that a Parquet file has only in the schema of Arrow within it
TEST(Feather, TheSchemaInAParquetFile) {
    const Table t = read(readFile("parquet/rounded.parquet"));
    EXPECT_EQ(t.column("far")->unit, "K");
    EXPECT_EQ(t.column("far")->description, "how far");
    EXPECT_EQ(t.column("id")->unit, "");
}

TEST(Feather, FlatBuffers) {
    const auto bytes = [](std::initializer_list<int> values) {
        std::string out;
        for (const int v : values) out += char(v);
        return out;
    };
    // the place of the table (12); its fields: 8 bytes of them, 12 of the table, one at 8, one that is not there; the table: back to its fields, "ab" at 4 from here, a number
    const std::string text = bytes({12, 0, 0, 0, 8, 0, 12, 0, 8, 0, 4, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 2, 0, 0, 0, 'a', 'b'});
    const tables::FlatBuffer b(text);
    const std::size_t root = b.root();
    EXPECT_EQ(root, 12u);
    EXPECT_EQ(b.number<std::int32_t>(root, 0), 7);
    EXPECT_EQ(b.text(root, 1), "ab");
    EXPECT_EQ(b.number<std::int32_t>(root, 2, 5), 5);
    EXPECT_TRUE(b.good());
    for (std::size_t n = 0; n < text.size(); ++n) {
        const std::string cut = text.substr(0, n);
        const tables::FlatBuffer c(cut);
        const std::size_t at = c.root();
        (void)c.number<std::int32_t>(at, 0);
        (void)c.text(at, 1);
        EXPECT_FALSE(c.good()) << n;
    }
}
