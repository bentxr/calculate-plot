// Parquet files: the values that pyarrow wrote in them (tools/oracle/make_parquet_oracle.py), and files that are wrong.
#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "tables/codecs.hpp"
#include "tables/thrift.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

using namespace calculate_plot;
using support::Json;
using tables::Codec;
using tables::decompressed;

namespace {

std::string readFile(const std::string& name) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/parquet/" + name, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}
Json oracle() {
    support::JsonError wrong;
    auto all = support::parseJson(readFile("parquet.json"), &wrong);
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
std::string bytes(std::initializer_list<int> values) {
    std::string out;
    for (const int v : values) out += char(v);
    return out;
}
std::string replaced(std::string s, const std::string& from, const std::string& to) {
    const std::size_t at = s.rfind(from);
    EXPECT_NE(at, std::string::npos);
    return at == std::string::npos ? s : s.replace(at, from.size(), to);
}

}  // namespace

// Every encoding, compression and version of the pages, over the same table
TEST(Parquet, WhatPyarrowWrites) {
    const Json all = oracle();
    ASSERT_GE(all.find("files")->items().size(), 12u);
    const std::vector<Json>& want = all.find("columns")->items();
    for (const Json& name : all.find("files")->items()) {
        SCOPED_TRACE(name.asString());
        const std::string content = readFile(name.asString() + ".parquet");
        ASSERT_TRUE(holdsTables(content));
        std::vector<ImportNote> notes;
        const Table t = read(content, {}, &notes);
        ASSERT_EQ(notes.size(), 3u);  // the lists, the maps, and the bytes that are no text
        for (const ImportNote& n : notes) EXPECT_EQ(n.kind, ImportNote::Kind::LeftOut);
        EXPECT_EQ(notes[0].column + "|" + notes[1].column + "|" + notes[2].column, "binary|list|map");
        EXPECT_EQ(notes[0].example + "|" + notes[1].example, "BYTE_ARRAY|LIST");
        ASSERT_EQ(t.columnNames().size(), want.size());
        for (std::size_t c = 0; c < want.size(); ++c) {
            const std::string columnName = want[c].find("name")->asString();
            ASSERT_EQ(t.columnNames()[c], columnName);
            const Column& got = *t.column(columnName);
            const std::vector<Json>& values = want[c].find("values")->items();
            ASSERT_EQ(got.size(), values.size());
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
        EXPECT_EQ(t.column("time")->unit, "s");
        ASSERT_EQ(t.parameters.size(), 2u);  // (and not what programs write of the types)
        EXPECT_TRUE(t.parameters[0] == (Parameter{"telescope", "of 2 m", "", ""}));
    }
}

TEST(Parquet, IdentifiersAndWhatIsTooLarge) {
    std::vector<ImportNote> notes;
    const Table t = read(readFile("rounded.parquet"), {}, &notes);
    const Json all = oracle();
    for (std::size_t i = 0; i < 3; ++i) EXPECT_EQ(t.column("id")->text(i), all.find("ids")->items()[i].asString());
    const Column& big = *t.column("big");
    EXPECT_EQ(big.type(), ColumnType::Real);
    EXPECT_EQ(big.real(0), 1);
    EXPECT_EQ(big.real(1), 18446744073709551616.0);
    EXPECT_TRUE(big.missing(2));
    ASSERT_EQ(notes.size(), 2u);
    EXPECT_EQ(notes[1].kind, ImportNote::Kind::Unread);  // the year 3000 is more than nanoseconds can hold
    EXPECT_EQ(notes[1].column + " " + notes[1].example, "far 32503680000000");
    EXPECT_EQ(notes[1].type, ColumnType::Time);
    EXPECT_EQ(notes[1].lines, std::vector<std::size_t>{3});
    EXPECT_TRUE(t.column("far")->missing(2));
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::RoundedIntegers);
    EXPECT_EQ(notes[0].example, "18446744073709551615");
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{2});
}

TEST(Parquet, ListedWithItsFirstRows) {
    std::string error;
    const std::string many = readFile("many.parquet");
    const auto tables = tablesIn(many, {}, &error);
    ASSERT_TRUE(tables) << error;
    ASSERT_EQ(tables->size(), 1u);
    EXPECT_EQ((*tables)[0].name, "");
    EXPECT_TRUE((*tables)[0].more);
    EXPECT_EQ((*tables)[0].sample.rows(), 200u);
    const Table t = read(many);
    ASSERT_EQ(t.rows(), 500u);
    for (std::size_t i = 0; i < 500; ++i) EXPECT_EQ(t.column("n")->integer(i) * 10 + t.column("same")->integer(i), std::int64_t(i) * 10 + 3);
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(many, 1, {}, &none, &error));
    EXPECT_EQ(error, "the file has no such table");
    const Table empty = read(readFile("empty.parquet"));
    EXPECT_EQ(empty.rows(), 0u);
    EXPECT_EQ(empty.columnNames(), (std::vector<std::string>{"flag", "word"}));
}

TEST(Parquet, WithChoicesAndProgress) {
    ReadOptions options;
    options.columns.resize(2);
    options.columns[0].skip = true;
    options.columns[1].type = ColumnType::Text;
    double last = 0;
    options.progress = [&](double done) { 
        EXPECT_GE(done, last);
        last = done;
        return true;
    };
    const Table t = read(readFile("many.parquet"), options);
    EXPECT_EQ(t.columnNames(), std::vector<std::string>{"same"});
    EXPECT_EQ(t.column("same")->text(499), "3");
    EXPECT_EQ(last, 1);
    options.progress = [](double) { return false; };
    std::vector<ImportNote> none;
    std::string error = "?";
    EXPECT_FALSE(readTableIn(readFile("many.parquet"), 0, options, &none, &error));
    EXPECT_EQ(error, "");
}

TEST(Parquet, WhatIsRefused) {
    const std::string good = readFile("snappy.parquet");
    EXPECT_EQ(refusal("PAR1"), "this Parquet file is cut short");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 10)), "this Parquet file is cut short: it has no end");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 4) + "PARE"), "this Parquet file is encrypted");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 8) + bytes({255, 255, 255, 127}) + "PAR1"), "this Parquet file is damaged: its description is not whole");
    EXPECT_EQ(refusal(good.substr(0, good.size() - 8) + bytes({3, 0, 0, 0}) + "PAR1"), "this Parquet file is damaged: its description cannot be read");
    std::string page = good;
    page.replace(4, 3000, std::string(3000, '\xFF'));
    EXPECT_EQ(refusal(page), "column 'flag' of this Parquet file is damaged, or the file is cut short");
    EXPECT_EQ(refusal(replaced(readFile("many.parquet"), "PAR1", "PARQ")), "this Parquet file is cut short: it has no end");
}

TEST(Parquet, Snappy) {
    EXPECT_EQ(decompressed(Codec::Snappy, bytes({3, 8, 'a', 'b', 'c'}), 3), "abc");
    // a literal whose length follows; copies with offsets of 11, 16 and 32 bits, one that repeats itself
    EXPECT_EQ(decompressed(Codec::Snappy, bytes({4, 0xF0, 3, 'a', 'b', 'c', 'd'}), 4), "abcd");
    EXPECT_EQ(decompressed(Codec::Snappy, bytes({6, 4, 'a', 'b', 0x01, 2}), 6), "ababab");
    EXPECT_EQ(decompressed(Codec::Snappy, bytes({5, 4, 'a', 'b', 0x0A, 2, 0}), 5), "ababa");
    EXPECT_EQ(decompressed(Codec::Snappy, bytes({5, 4, 'a', 'b', 0x0B, 1, 0, 0, 0}), 5), "abbbb");
    for (const std::string& bad : {bytes({}), bytes({4, 8, 'a', 'b', 'c'}), bytes({3, 8, 'a', 'b'}), bytes({6, 4, 'a', 'b', 0x01, 3}), bytes({6, 4, 'a', 'b', 0x01, 0}), bytes({6, 4, 'a', 'b', 0x01}), bytes({255, 255, 255, 255, 255, 1}), bytes({3, 12, 'a', 'b', 'c', 'd'})})
        EXPECT_FALSE(decompressed(Codec::Snappy, bad, bad.empty() ? 0 : std::size_t(bad[0] & 127)));
}

TEST(Parquet, Lz4) {
    EXPECT_EQ(decompressed(Codec::Lz4Block, bytes({0x30, 'a', 'b', 'c'}), 3), "abc");
    EXPECT_EQ(decompressed(Codec::Lz4Block, bytes({0}), 0), "");
    const std::string repeated = bytes({0x2F, 'a', 'b', 2, 0, 1, 0x10, 'z'});  // "ab", then 4 + 15 + 1 more of it
    EXPECT_EQ(decompressed(Codec::Lz4Block, repeated, 23), "ababababababababababab" "z");
    EXPECT_FALSE(decompressed(Codec::Lz4Block, repeated, 22));
    EXPECT_FALSE(decompressed(Codec::Lz4Block, repeated, 24));
    for (const std::string& bad : {bytes({0x30, 'a', 'b'}), bytes({0x2F, 'a', 'b', 3, 0, 1, 0x10, 'z'}), bytes({0x2F, 'a', 'b', 0, 0, 1, 0x10, 'z'}), bytes({0x2F, 'a', 'b', 2}), bytes({0xF0})}) EXPECT_FALSE(decompressed(Codec::Lz4Block, bad, 23));
    // in frames: a compressed block and one that is not, with checksums
    const std::string head = bytes({4, 0x22, 0x4D, 0x18}), end = bytes({0, 0, 0, 0});
    EXPECT_EQ(decompressed(Codec::Lz4Frame, head + bytes({0x60, 0x40, 0, 8, 0, 0, 0}) + repeated + bytes({2, 0, 0, 0x80, 'x', 'y'}) + end, 25), "abababababababababababzxy");
    EXPECT_EQ(decompressed(Codec::Lz4Frame, head + bytes({0x7C, 0x40, 2, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 0, 0x80, 'x', 'y', 9, 9, 9, 9}) + end, 2), "xy");
    for (const std::string& bad : {head, head + bytes({0x20, 0x40, 0}) + end, head + bytes({0x61, 0x40, 0}) + end, head + bytes({0x60, 0x40, 0, 2, 0, 0, 0x80, 'x'}), head + bytes({0x60, 0x40, 0, 2, 0, 0, 0x80, 'x', 'y'})}) EXPECT_FALSE(decompressed(Codec::Lz4Frame, bad, 2));
    // as Hadoop writes it, or the block alone
    EXPECT_EQ(decompressed(Codec::Lz4Hadoop, bytes({0, 0, 0, 23, 0, 0, 0, 8}) + repeated + bytes({0, 0, 0, 1, 0, 0, 0, 2, 0x10, 'q'}), 24), "abababababababababababzq");
    EXPECT_EQ(decompressed(Codec::Lz4Hadoop, repeated, 23)->size(), 23u);
    EXPECT_FALSE(decompressed(Codec::Lz4Hadoop, bytes({0, 0, 0, 23, 0, 0, 0, 9}) + repeated, 23));
}

TEST(Parquet, TheOtherCodecsSayWhenTheyFail) {
    for (const Codec c : {Codec::Gzip, Codec::Brotli, Codec::Zstandard, Codec::None}) {
        EXPECT_FALSE(decompressed(c, "abc", 4));
        EXPECT_FALSE(decompressed(c, "", 4));
    }
    EXPECT_EQ(decompressed(Codec::None, "abc", 3), "abc");
}

TEST(Parquet, Thrift) {
    using T = tables::ThriftReader;
    // field 1: 5 (i32), field 3: true, field 20 (its number written whole): "ab", field 21: a list of two lists, one empty; a map; the end
    const std::string text = bytes({0x15, 10, 0x21, 0x08, 40, 2, 'a', 'b', 0x19, 0x29, 0x15, 2, 0x05, 0x1B, 1, 0x85, 1, 'k', 8, 0});
    T all(text);
    std::string seen;
    all.structure([&](int id, int type) {
        seen += std::to_string(id) + ":" + std::to_string(type) + " ";
        if (type == T::I32) return seen += std::to_string(all.integer()) + " ", true;
        if (type == T::Binary) return seen += std::string(all.binary()) + " ", true;
        return false;
    });
    EXPECT_TRUE(all.good());
    EXPECT_EQ(seen, "1:5 5 3:1 20:8 ab 21:9 22:11 ");
    EXPECT_EQ(all.at(), text.size());
    for (std::size_t n = 0; n < text.size(); ++n) {
        T cut(std::string_view(text).substr(0, n));
        cut.structure([](int, int) { return false; });
        EXPECT_FALSE(cut.good()) << n;
    }
    const std::string nested(1000, '\x1C');
    T deep(nested);
    deep.structure([](int, int) { return false; });
    EXPECT_FALSE(deep.good());
}
