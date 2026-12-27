// VOTables: the values that astropy reads (tools/oracle/make_votable_oracle.py), and documents that it does not write.
#include "calculate-plot/tables.hpp"
#include "support/base64.hpp"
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

const std::string kOracle = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/";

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
std::string document(const std::string& inside) { return "<?xml version='1.0'?>\n<VOTABLE version='1.4' xmlns='http://www.ivoa.net/xml/VOTable/v1.3'><RESOURCE>" + inside + "</RESOURCE></VOTABLE>"; }
// A table with these columns, and a row for each list of cells
std::string rows(const std::string& fields, const std::vector<std::vector<std::string>>& cells) {
    std::string out = "<TABLE name='t'>" + fields + "<DATA><TABLEDATA>";
    for (const auto& row : cells) {
        out += "<TR>";
        for (const std::string& cell : row) out += "<TD>" + cell + "</TD>";
        out += "</TR>\n";
    }
    return document(out + "</TABLEDATA></DATA></TABLE>");
}
std::string stream(const std::string& fields, const std::string& bytes, const std::string& kind = "BINARY") {
    return document("<TABLE name='t'>" + fields + "<DATA><" + kind + "><STREAM encoding='base64'>\n" + support::encodeBase64(bytes) + "\n</STREAM></" + kind + "></DATA></TABLE>");
}
std::string field(const std::string& name, const std::string& type, const std::string& more = "", const std::string& inside = "") {
    return "<FIELD name='" + name + "' datatype='" + type + "' " + more + ">" + inside + "</FIELD>";
}
std::string bytes(std::initializer_list<int> values) {
    std::string out;
    for (const int v : values) out += char(v);
    return out;
}

}  // namespace

TEST(Votable, WhatAstropyReads) {
    support::JsonError wrong;
    const auto all = support::parseJson(readFile(kOracle + "votable/votable.json"), &wrong);
    ASSERT_TRUE(all);
    for (const char* name : {"tabledata", "binary", "binary2"}) {
        SCOPED_TRACE(name);
        const std::string content = readFile(kOracle + "votable/" + name + ".vot");
        ASSERT_TRUE(holdsTables(content));
        std::string error;
        const auto tables = tablesIn(content, {}, &error);
        ASSERT_TRUE(tables) << error;
        const std::vector<Json>& want = all->find(name)->items();
        ASSERT_EQ(tables->size(), want.size());
        for (std::size_t k = 0; k < want.size(); ++k) {
            std::vector<ImportNote> notes;
            const Table t = read(content, k, {}, &notes);
            EXPECT_EQ(t.name, want[k].find("name")->asString());
            EXPECT_EQ((*tables)[k].name, t.name);
            EXPECT_EQ((*tables)[k].more, t.rows() > 200);
            EXPECT_EQ((*tables)[k].sample.rows(), std::min<std::size_t>(200, t.rows()));
            EXPECT_EQ((*tables)[k].sample.columnNames(), t.columnNames());
            ASSERT_EQ(notes.size(), k == 0 ? 2u : 0u);  // the complex numbers and the lists of any length
            for (const ImportNote& n : notes) EXPECT_EQ(n.kind, ImportNote::Kind::LeftOut);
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
                    if (got.missing(r) || v.isNull()) {  // (astropy masks NaN, and gives an empty text)
                        EXPECT_TRUE(v.isNull() ? got.missing(r) || (got.type() == ColumnType::Real && std::isnan(got.real(r))) : v.isString() && v.asString().empty()) << where;
                        continue;
                    }
                    if (v.isString()) EXPECT_EQ(got.text(r), v.asString()) << where;
                    else if (v.isBool()) EXPECT_EQ(got.boolean(r), v.asBool()) << where;
                    else if (const Json* integer = v.find("integer")) EXPECT_EQ(std::to_string(got.integer(r)), integer->asString()) << where;
                    else {
                        const double real = std::strtod(v.find("real")->asString().c_str(), nullptr);
                        EXPECT_TRUE(real == got.real(r) && std::signbit(real) == std::signbit(got.real(r))) << where << " " << got.real(r) << " " << real;
                    }
                }
            }
        }
    }
}

TEST(Votable, WhatIsSaidOfTheTable) {
    const std::string text = R"(<?xml version="1.0"?>
<!-- made by hand -->
<!DOCTYPE VOTABLE SYSTEM "http://us-vo.org/xml/VOTable.dtd">
<v:VOTABLE xmlns:v="http://www.ivoa.net/xml/VOTable/v1.3" version="1.4">
 <v:DESCRIPTION>All of it</v:DESCRIPTION>
 <v:RESOURCE><v:INFO name="QUERY_STATUS" value="OK"/>
  <v:COOSYS ID="c" system="ICRS" epoch="J2015.5"/><v:TIMESYS ID="t" timeorigin="2455197.5" timescale="TCB" refposition="BARYCENTER"/>
  <v:TABLE name="gaia">
   <v:DESCRIPTION>Stars
     near by</v:DESCRIPTION>
   <v:PARAM name="limit" value="12.5" unit="mag" datatype="float"><v:DESCRIPTION>of brightness</v:DESCRIPTION></v:PARAM>
   <v:FIELD name="ra" datatype="double" unit="deg" ucd="pos.eq.ra;meta.main"><v:DESCRIPTION>Right  ascension</v:DESCRIPTION></v:FIELD>
   <v:FIELD ID="col2" datatype="double" ucd="pos.eq.dec"/>
   <v:GROUP><v:FIELDref ref="col2"/><v:PARAM name="inner" datatype="int" value=" 3 "/></v:GROUP>
   <v:DATA><v:TABLEDATA><v:TR><v:TD>1.5</v:TD><v:TD>-2</v:TD></v:TR></v:TABLEDATA></v:DATA>
  </v:TABLE>
  <v:INFO name="after" value="1">more
     rows</v:INFO>
 </v:RESOURCE>
</v:VOTABLE>)";
    ASSERT_TRUE(holdsTables(text));
    const Table t = read(text);
    EXPECT_EQ(t.name, "gaia");
    EXPECT_EQ(column(t, "ra"), "1.5");
    EXPECT_EQ(column(t, "col2"), "-2.0");
    EXPECT_EQ(t.column("ra")->unit, "deg");
    EXPECT_EQ(t.column("ra")->description, "Right ascension (pos.eq.ra;meta.main)");
    EXPECT_EQ(t.column("col2")->description, "(pos.eq.dec)");
    const std::vector<Parameter> want = {{"DESCRIPTION", "Stars near by", "", ""}, {"limit", "12.5", "mag", "of brightness"}, {"inner", "3", "", ""}, {"QUERY_STATUS", "OK", "", ""},
                                         {"COOSYS", "ICRS", "", "epoch J2015.5"}, {"TIMESYS", "2455197.5", "", "TCB BARYCENTER"}, {"after", "1", "", "more rows"}, {"DESCRIPTION", "All of it", "", ""}};
    ASSERT_EQ(t.parameters.size(), want.size());
    for (std::size_t i = 0; i < want.size(); ++i) EXPECT_TRUE(t.parameters[i] == want[i]) << t.parameters[i].name << ": " << t.parameters[i].value << ", " << t.parameters[i].description;
    std::string error;
    EXPECT_TRUE(tablesIn(text, {}, &error)->at(0).sample.parameters == t.parameters);
}

TEST(Votable, CellsOfText) {
    std::vector<ImportNote> notes;
    const Table t = read(rows(field("n", "int") + field("i", "short", "", "<VALUES null='-1'/>") + field("x", "float") + field("b", "boolean") + field("d", "char", "arraysize='*' xtype='timestamp'")
                                  + field("e", "char", "arraysize='*' xtype='timestamp'") + field("v", "double", "arraysize='2'") + field("z", "bit", "arraysize='3'"),
                              {{"0x1F", "-1", "0.1", "true", "2026-01-02T03:04:05", "2026-01-02", "1 2", "1 0 1"}, {" 7 ", "3", "1e999", "?", "", "soon", "3", "011"}, {"1.5", "abc", "x", "yes", "2026-01-03", "", "", ""}, {"", "5"}}),
                         0, {}, &notes);
    EXPECT_EQ(column(t, "n"), "31|7|-|-");
    EXPECT_EQ(column(t, "i"), "-|3|-|5");
    EXPECT_EQ(column(t, "b"), "True|-|-|-");
    EXPECT_EQ(t.column("x")->real(0), double(0.1f));  // as the type says
    EXPECT_TRUE(std::isinf(t.column("x")->real(1)));
    EXPECT_EQ(t.column("d")->type(), ColumnType::Time);
    EXPECT_EQ(column(t, "d"), "2026-01-02T03:04:05|-|2026-01-03|-");
    EXPECT_EQ(column(t, "e"), "2026-01-02|soon|-|-");  // not every one is a date
    EXPECT_EQ(column(t, "v[0]"), "1.0|3.0|-|-");
    EXPECT_EQ(column(t, "v[1]"), "2.0|-|-|-");
    EXPECT_EQ(column(t, "z[0]") + column(t, "z[1]") + column(t, "z[2]"), "True|False|-|-False|True|-|-True|True|-|-");
    ASSERT_EQ(notes.size(), 5u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].column + notes[1].column + notes[2].column + notes[3].column, "nixb");
    EXPECT_EQ(notes[1].example, "abc");
    EXPECT_EQ(notes[1].type, ColumnType::Integer);
    EXPECT_EQ(notes[1].lines, std::vector<std::size_t>{3});
    EXPECT_EQ(notes[4].kind, ImportNote::Kind::ShortRows);
    EXPECT_EQ(notes[4].count, 1u);
    EXPECT_EQ(notes[4].lines, std::vector<std::size_t>{4});
}

// What a text cannot be in a stream, and what programs do differently
TEST(Votable, CellsOfBytes) {
    const std::string fields = field("c", "char") + field("s", "char", "arraysize='4'") + field("l", "boolean") + field("b", "bit") + field("n", "short", "", "<VALUES null='7'/>") + field("m", "char", "arraysize='2x*'") + field("k", "unsignedByte");
    const std::string row = bytes({'a', 'x', 'y', 0, 'z', '1', 0x80, 0, 7, 0, 0, 0, 4, 'p', 'q', 'r', 's', 200}), other = bytes({0, ' ', 'x', ' ', ' ', ' ', 0x08, 0xFF, 0xFE, 0, 0, 0, 0, 1});
    std::vector<ImportNote> notes;
    const Table t = read(stream(fields, row + other), 0, {}, &notes);
    EXPECT_EQ(column(t, "c"), "a|-");
    EXPECT_EQ(column(t, "s"), "xy| x  ");
    EXPECT_EQ(column(t, "l"), "True|-");
    EXPECT_EQ(column(t, "b"), "True|True");
    EXPECT_EQ(column(t, "n"), "-|-2");
    EXPECT_EQ(column(t, "k"), "200|1");
    ASSERT_EQ(notes.size(), 1u);  // a list of texts
    EXPECT_EQ(notes[0].example, "char[2x*]");
    // before each row of BINARY2, a bit for each cell that is missing
    const Table two = read(stream(fields, bytes({0x42}) + row + bytes({0x00}) + other, "BINARY2"));
    EXPECT_EQ(column(two, "s"), "-| x  ");
    EXPECT_EQ(column(two, "k"), "-|1");
    EXPECT_EQ(column(two, "c"), "a|-");
    EXPECT_EQ(refusal(stream(fields, row + other.substr(0, 9))), "this VOTable is damaged: the rows of 't' are cut short");
    EXPECT_EQ(refusal(stream(field("m", "char", "arraysize='*'"), bytes({255, 255, 255, 255}))), "this VOTable is damaged: the rows of 't' are cut short");
    EXPECT_EQ(refusal(stream(field("m", "quaternion"), "abc")), "this VOTable is damaged: column 'm' has a type that is none: 'quaternion', ''");
    EXPECT_EQ(refusal(stream(field("m", "int", "arraysize='0'"), "abc")), "this VOTable is damaged: the rows of 't' are of no columns");
}

TEST(Votable, AFitsFileInside) {
    const std::string fits = readFile(kOracle + "fits/text.fits");
    const Table alone = read(fits);
    std::string text = stream(field("i", "int", "unit='K'", "<DESCRIPTION>counted</DESCRIPTION>"), fits, "FITS");
    const Table t = read(text);
    EXPECT_EQ(t.name, "t");
    EXPECT_EQ(t.columnNames(), alone.columnNames());
    EXPECT_EQ(column(t, "i"), column(alone, "i"));
    EXPECT_EQ(t.column("i")->unit, "K");
    EXPECT_EQ(t.column("i")->description, "counted");
    EXPECT_EQ(t.column("f")->unit, "m");
    text.replace(text.find("<FITS>"), 6, "<FITS extnum='2'>");
    EXPECT_EQ(refusal(text), "the rows of 't': the FITS file has no table 2");
    // the second of the tables of another
    text = stream(field("n", "int"), readFile(kOracle + "fits/binary.fits"), "FITS");
    text.replace(text.find("<FITS>"), 6, "<FITS extnum='4'>");
    std::string error;
    const auto listed = tablesIn(text, {}, &error);
    ASSERT_TRUE(listed) << error;
    EXPECT_TRUE(listed->at(0).more);
    EXPECT_EQ(listed->at(0).sample.rows(), 200u);
    EXPECT_EQ(read(text).rows(), 500u);
}

TEST(Votable, SeveralTables) {
    const std::string cells = "<DATA><TABLEDATA><TR><TD>1</TD></TR></TABLEDATA></DATA>";
    const std::string text = document("<TABLE ID='a'>" + field("x", "int") + cells + "</TABLE><TABLE/><RESOURCE><TABLE name='b' ref='a'>" + cells + "</TABLE></RESOURCE><TABLE name='c'>" + field("y", "int") + "</TABLE>");
    std::string error;
    const auto all = tablesIn(text, {}, &error);
    ASSERT_TRUE(all) << error;
    ASSERT_EQ(all->size(), 3u);  // (the one without columns is none)
    EXPECT_EQ((*all)[0].name + (*all)[1].name + (*all)[2].name, "abc");
    EXPECT_EQ(column(read(text, 1), "x"), "1");  // as the table that it refers to
    EXPECT_EQ(read(text, 2).columnNames(), std::vector<std::string>{"y"});
    EXPECT_EQ(read(text, 2).rows(), 0u);
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(text, 3, {}, &none, &error));
    EXPECT_EQ(error, "the file has no such table");
}

TEST(Votable, WithChoicesAndProgress) {
    const std::string text = rows(field("a", "int") + field("v", "int", "arraysize='2'") + field("b", "char", "arraysize='*'"), {{"1", "2 3", "4"}, {"5", "6 7", "x"}});
    ReadOptions options;
    options.columns.resize(4);
    options.columns[1].skip = true;
    options.columns[3].type = ColumnType::Integer;
    std::vector<ImportNote> notes;
    const Table t = read(text, 0, options, &notes);
    EXPECT_EQ(t.columnNames(), (std::vector<std::string>{"a", "v[1]", "b"}));
    EXPECT_EQ(column(t, "v[1]"), "3|7");
    EXPECT_EQ(column(t, "b"), "4|-");
    ASSERT_EQ(notes.size(), 1u);
    EXPECT_EQ(notes[0].kind, ImportNote::Kind::Unread);
    EXPECT_EQ(notes[0].lines, std::vector<std::size_t>{2});
    double last = 0;
    options.progress = [&](double done) { return last = done, true; };
    EXPECT_EQ(read(text, 0, options).rows(), 2u);
    EXPECT_EQ(last, 1);
    options.progress = [](double) { return false; };
    std::string error = "?";
    EXPECT_FALSE(readTableIn(text, 0, options, &notes, &error));
    EXPECT_EQ(error, "");
}

TEST(Votable, WhatIsRefused) {
    const std::string one = field("x", "int");
    EXPECT_EQ(refusal(document("")), "this VOTable has no tables");
    EXPECT_EQ(refusal(document("<INFO name='QUERY_STATUS' value='ERROR'>no such\n column</INFO>")), "this VOTable has no tables: no such column");
    EXPECT_EQ(refusal(rows(one, {{"1"}, {"1", "2"}})), "this VOTable is damaged: row 2 of 't' has more cells than there are columns");
    EXPECT_EQ(refusal("<VOTABLE><RESOURCE>"), "this VOTable is damaged: line 1: no element found");
    EXPECT_EQ(refusal(document("<TABLE name='t'>" + one + "<TABLE/></TABLE>")), "this VOTable is damaged: a table is within another");
    std::string text = stream(one, "abcd");
    EXPECT_EQ(refusal(std::string(text).replace(text.find("encoding='base64'"), 17, "href='ftp://x/y'")), "the rows of 't' are not in this VOTable but at ftp://x/y");
    EXPECT_EQ(refusal(std::string(text).replace(text.find("'base64'"), 8, "'gzip'")), "the rows of 't' are encoded in a way that is not read: 'gzip'");
    EXPECT_EQ(refusal(std::string(text).replace(text.find("YWJj"), 4, "YW%j")), "this VOTable is damaged: the rows of 't' are not base64");
    // entities can make a small document huge: a document type with declarations of its own is refused
    EXPECT_EQ(refusal("<!DOCTYPE VOTABLE [<!ENTITY a 'b'>]>\n<VOTABLE/>"), "this VOTable is damaged: line 1: it has a document type");
    // nothing but a great number of empty cells
    std::string many = "<TABLE name='t'>";
    for (int i = 0; i < 200; ++i) many += field("x" + std::to_string(i), "int", "arraysize='256'");
    many += "<DATA><TABLEDATA>";
    for (int i = 0; i < 2000; ++i) many += "<TR/>";
    std::string error;
    std::vector<ImportNote> none;
    EXPECT_FALSE(readTableIn(document(many + "</TABLEDATA></DATA></TABLE>"), 0, {}, &none, &error));
    EXPECT_EQ(error, "the table 't' is too large");
}

TEST(Votable, IsToldByItsBeginning) {
    for (const char* text : {"<VOTABLE>", "<VOTABLE\nversion='1'", "\xEF\xBB\xBF <?xml version='1.0'?><!-- <x> -->\n<vot:VOTABLE>", "<VOTABLE/>"}) EXPECT_TRUE(holdsTables(text)) << text;
    for (const char* text : {"<VOTABLES>", "<html><VOTABLE>", "VOTABLE", "<", "", "<!-- <VOTABLE>", "<?xml", "a,b\n1,2\n"}) EXPECT_FALSE(holdsTables(text)) << text;
}
