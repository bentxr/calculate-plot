// Project files: read back as they were, by this library and by Python's zipfile (tools/oracle/make_project_oracle.py).
#include "calculate-plot/tables.hpp"
#include "tables/zip.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <random>
#include <sstream>
#include <string>

using namespace calculate_plot;

namespace {

const std::string kOracle = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/";

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

// The project of make_project_oracle.py
Project example() {
    Table t;
    t.name = "my stars";
    std::string error;
    ExpressionError why;
    Column n(ColumnType::Integer), flux(ColumnType::Real), ok(ColumnType::Boolean), kind(ColumnType::Text), when(ColumnType::Time);
    n.appendInteger(1), n.appendInteger(std::numeric_limits<std::int64_t>::min()), n.appendInteger(std::numeric_limits<std::int64_t>::max());
    flux.appendReal(0.1), flux.appendMissing(), flux.appendReal(std::numeric_limits<double>::infinity());
    flux.unit = "mJy", flux.description = "at 5 GHz";
    ok.appendBoolean(true), ok.appendBoolean(false), ok.appendMissing();
    kind.appendMissing(), kind.appendText(""), kind.appendText("\xe6\xbc\xa2 a");
    when.appendTime(0), when.appendTime(-1), when.appendTime(1767225600000000000);
    EXPECT_TRUE(t.addColumn("n", n, &error) && t.addColumn("flux \xce\x94", flux, &error) && t.addColumn("ok", ok, &error) && t.addColumn("kind", kind, &error) &&
                t.addColumn("when", when, &error));
    EXPECT_TRUE(t.addSubset("large", "n > 0", &why) && t.addSubset("last", std::vector<bool>{false, false, true}, &why) && t.addSubset("both", "large & last", &why));
    Project p;
    p.tables = {t, Table()};
    p.tables[1].name = "empty";
    p.figures = {{"First", "{\"version\": 1,\n \"calls\": []}"}};
    p.application = std::string("\x00\xff", 2) + "anything";
    return p;
}

void expectEqual(const Column& got, const Column& want) {
    ASSERT_EQ(got.type(), want.type());
    ASSERT_EQ(got.size(), want.size());
    EXPECT_EQ(got.missingCount(), want.missingCount());
    EXPECT_EQ(got.unit, want.unit);
    EXPECT_EQ(got.description, want.description);
    for (std::size_t i = 0; i < got.size(); ++i) {
        ASSERT_EQ(got.missing(i), want.missing(i)) << i;
        switch (got.type()) {
        case ColumnType::Integer:
        case ColumnType::Time: ASSERT_EQ(got.integer(i), want.integer(i)) << i; break;
        case ColumnType::Real: ASSERT_TRUE(got.real(i) == want.real(i) || (std::isnan(got.real(i)) && std::isnan(want.real(i)))) << i; break;
        case ColumnType::Boolean: ASSERT_EQ(got.boolean(i), want.boolean(i)) << i; break;
        case ColumnType::Text: ASSERT_EQ(got.text(i), want.text(i)) << i; break;
        }
    }
}

void expectEqual(const Project& got, const Project& want) {
    ASSERT_EQ(got.tables.size(), want.tables.size());
    for (std::size_t i = 0; i < got.tables.size(); ++i) {
        const Table &g = got.tables[i], &w = want.tables[i];
        EXPECT_EQ(g.name, w.name);
        ASSERT_EQ(g.columnNames(), w.columnNames());
        for (const std::string& c : g.columnNames()) expectEqual(*g.column(c), *w.column(c));
        ASSERT_EQ(g.subsetNames(), w.subsetNames());
        for (const std::string& s : g.subsetNames()) {
            EXPECT_EQ(g.subset(s)->expression, w.subset(s)->expression);
            EXPECT_EQ(g.subset(s)->rows, w.subset(s)->rows);
        }
    }
    ASSERT_EQ(got.figures.size(), want.figures.size());
    for (std::size_t i = 0; i < got.figures.size(); ++i) {
        EXPECT_EQ(got.figures[i].name, want.figures[i].name);
        EXPECT_EQ(got.figures[i].file, want.figures[i].file);
    }
    EXPECT_EQ(got.application, want.application);
}

// Why a project with this document, and the example's other files less `without`, is refused
std::string refusal(const std::string& document, const std::string& without = "", const std::string& changed = "", const std::string& contents = "") {
    tables::ZipReader r;
    tables::ZipWriter w;
    std::string error;
    const std::string bytes = writeProject(example(), &error);
    EXPECT_TRUE(r.open(bytes, &error)) << error;
    for (const char* name : {"tables/0/column-0", "tables/0/column-1", "tables/0/column-2", "tables/0/column-3", "tables/0/column-4", "tables/0/subset-1", "figures/0.json", "application"}) {
        std::string s;
        if (name == without || !r.read(name, &s, &error)) continue;
        w.add(name, name == changed ? contents : s);
    }
    std::string own;
    r.read("document.json", &own, &error);
    w.add("document.json", document.empty() ? own : document);
    error.clear();
    return readProject(w.finish(), &error) ? "" : error;
}

std::string documentOf(const std::string& tables) { return R"({"format": "calculate-plot project", "version": 1, "figures": [], "tables": [)" + tables + "]}"; }

}  // namespace

TEST(ProjectFiles, RoundTrip) {
    std::string error;
    const std::string bytes = writeProject(example(), &error);
    ASSERT_EQ(error, "");
    const auto back = readProject(bytes, &error);
    ASSERT_TRUE(back.has_value()) << error;
    expectEqual(*back, example());
    EXPECT_EQ(writeProject(*back, &error), bytes);
    const auto nothing = readProject(writeProject(Project(), &error), &error);
    ASSERT_TRUE(nothing.has_value()) << error;
    expectEqual(*nothing, Project());
}

TEST(ProjectFiles, WrittenByPython) {
    std::string error;
    const auto p = readProject(readFile(kOracle + "project-by-python.zip"), &error);
    ASSERT_TRUE(p.has_value()) << error;
    expectEqual(*p, example());
}

TEST(ProjectFiles, TheBytesThatPythonRead) {
    std::string error;
    const std::string bytes = writeProject(example(), &error);
    if (std::getenv("CALCULATE_PLOT_WRITE_PROJECT")) std::ofstream(kOracle + "project.zip", std::ios::binary) << bytes;
    EXPECT_TRUE(bytes == readFile(kOracle + "project.zip"));
}

TEST(ProjectFiles, ManyRows) {
    std::mt19937_64 random(9);
    Column x(ColumnType::Real), s(ColumnType::Text);
    for (int i = 0; i < 100003; ++i) {
        if (random() % 5 == 0) x.appendMissing();
        else x.appendReal(double(random()) / 3);
        if (random() % 7 == 0) s.appendMissing();
        else s.appendText(std::string(random() % 4, char('a' + random() % 26)));
    }
    Project p;
    p.tables.resize(1);
    std::string error;
    ASSERT_TRUE(p.tables[0].addColumn("x", x, &error) && p.tables[0].addColumn("s", s, &error));
    const auto back = readProject(writeProject(p, &error), &error);
    ASSERT_TRUE(back.has_value()) << error;
    expectEqual(*back, p);
}

TEST(ProjectFiles, WhatIsWrongIsRefused) {
    const std::string damaged = "this project file is damaged: ";
    EXPECT_EQ(refusal(""), "");
    std::string error;
    EXPECT_FALSE(readProject("x,y\n1,2\n", &error));
    EXPECT_EQ(error, "this is not a project file (this is not a zip archive)");
    tables::ZipWriter other;
    other.add("word/document.xml", "<a/>");
    EXPECT_FALSE(readProject(other.finish(), &error));
    EXPECT_EQ(error, "this is not a project file (the archive has no 'document.json')");
    EXPECT_EQ(refusal("[1"), damaged + "document.json");
    EXPECT_EQ(refusal("{}"), "this is not a project file (document.json does not say so)");
    EXPECT_EQ(refusal(R"({"format": "calculate-plot project", "version": 2})"), "this project file was written by a newer version");
    EXPECT_EQ(refusal("", "tables/0/column-1"), damaged + "the archive has no 'tables/0/column-1'");
    EXPECT_EQ(refusal("", "figures/0.json"), damaged + "the archive has no 'figures/0.json'");
    EXPECT_EQ(refusal("", "", "tables/0/column-0", "123"), damaged + "column 'n' of table 'my stars'");
    EXPECT_EQ(refusal("", "", "tables/0/subset-1", "12"), damaged + "subset 'last' of table 'my stars'");
    EXPECT_EQ(refusal("", "", "tables/0/column-2", std::string("\x07\x01\x02\x00", 4)), damaged + "column 'ok' of table 'my stars'");
    const auto texts = [](std::uint8_t a, std::uint8_t b, std::uint8_t c, const std::string& bytes) {
        std::string s = "\x07";
        for (const std::uint8_t end : {a, b, c}) s += char(end), s += std::string(7, '\0');
        return s + bytes;
    };
    EXPECT_EQ(refusal("", "", "tables/0/column-3", texts(1, 2, 3, "abc")), "");
    for (const std::string& wrong : {texts(2, 1, 3, "abc"), texts(1, 2, 4, "abc"), texts(1, 2, 2, "abc"), texts(1, 1, 1, "\xff"), texts(1, 2, 2, "\xc3\xa9"), std::string("\x07")})
        EXPECT_EQ(refusal("", "", "tables/0/column-3", wrong), damaged + "column 'kind' of table 'my stars'");
    const std::string column = R"({"name": "a", "type": "integer", "unit": "", "description": "", "missing": false})";
    EXPECT_EQ(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [)" + column + R"(], "subsets": []})")), "");
    for (const std::string rows : {"4", "-1", "2.5", "1e3", "2305843009213693955", "99999999999999999999", "\"3\""})  // (one of them times 8 is 24 again in 64 bits)
        EXPECT_NE(refusal(documentOf(R"({"name": "t", "rows": )" + rows + R"(, "columns": [)" + column + R"(], "subsets": []})")), "") << rows;
    EXPECT_NE(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [], "subsets": []})")), "");
    EXPECT_NE(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [{"name": "a"}], "subsets": []})")), "");
    EXPECT_NE(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [{"name": "a", "type": "complex"}], "subsets": []})")), "");
    EXPECT_NE(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [{"name": "", "type": "integer"}], "subsets": []})")), "");
    EXPECT_EQ(refusal(documentOf(R"({"name": "t", "rows": 3, "columns": [)" + column + R"(], "subsets": [{"name": "s", "expression": "b > 1"}]})")),
              damaged + "subset 's' of table 't': there is no column 'b'");
    EXPECT_NE(refusal(documentOf("7")), "");
}

TEST(ProjectFiles, DerivedColumns) {
    Project p = example();
    ExpressionError why;
    std::string error;
    ASSERT_TRUE(p.tables[0].addDerivedColumn("twice", "n * 2.0", &why) && p.tables[0].addSubset("high", "twice > 1", &why) &&
                p.tables[0].addDerivedColumn("in", "np.where(high, 1, 0)", &why)) << why.message;
    p.tables[0].moveColumn("in", 0);  // before what it is made of
    const auto back = readProject(writeProject(p, &error), &error);
    ASSERT_TRUE(back.has_value()) << error;
    expectEqual(*back, p);
    EXPECT_EQ(back->tables[0].columnExpression("twice"), "n * 2.0");
    EXPECT_EQ(back->tables[0].columnExpression("in"), "np.where(high, 1, 0)");
    EXPECT_EQ(back->tables[0].columnExpression("n"), "");
    // what cannot be so
    const auto one = [](const std::string& expression) {
        return documentOf(R"({"name": "t", "rows": 3, "columns": [{"name": "a", "type": "integer", "unit": "", "description": "", "missing": false, "expression": )" +
                          expression + R"(}], "subsets": []})");
    };
    EXPECT_EQ(refusal(one("\"index\"")), "");
    EXPECT_EQ(refusal(one("\"a\"")), "this project file is damaged: table 't': 'a' would be made of itself");
    EXPECT_EQ(refusal(one("\"none\"")), "this project file is damaged: column 'a' of table 't': there is no column 'none'");
    EXPECT_EQ(refusal(one("\"index * 0.5\"")), "this project file is damaged: column 'a' of table 't': its expression makes a real number, not a whole number");
    EXPECT_NE(refusal(one("7")), "");
}

TEST(ProjectFiles, ParametersOfATable) {
    Project p = example();
    p.tables[0].parameters = {{"EPOCH", "2016.0", "yr", "of the positions"}, {"COMMENT", "one", "", ""}, {"COMMENT", "two \xce\x94\n", "", ""}};
    p.tables[1].parameters = {{"", "", "", ""}};  // of a table without columns, and one that says nothing
    std::string error;
    const auto got = readProject(writeProject(p, &error), &error);
    ASSERT_TRUE(got.has_value()) << error;
    expectEqual(*got, p);
    EXPECT_EQ(got->tables[0].parameters, p.tables[0].parameters);
    EXPECT_EQ(got->tables[1].parameters, p.tables[1].parameters);
    // a file that has none is as it was before there were any
    tables::ZipReader r;
    std::string document;
    const std::string bytes = writeProject(example(), &error);
    ASSERT_TRUE(r.open(bytes, &error) && r.read("document.json", &document, &error)) << error;
    EXPECT_EQ(document.find("parameters"), std::string::npos);
    const auto with = [](const std::string& parameters) { return refusal(documentOf(R"({"name": "t", "rows": 0, "columns": [], "subsets": [], "parameters": )" + parameters + "}")); };
    EXPECT_EQ(with("[]"), "");
    EXPECT_EQ(with(R"([{"name": "a", "value": "1", "unit": "", "description": ""}])"), "");
    for (const char* wrong : {"7", "[7]", R"([{"name": "a", "value": 1, "unit": "", "description": ""}])", R"([{"name": "a", "value": "1", "unit": ""}])"})
        EXPECT_EQ(with(wrong), "this project file is damaged: document.json") << wrong;
}

TEST(ProjectFiles, TruncatedOrChanged) {
    std::string error;
    const std::string bytes = writeProject(example(), &error);
    for (std::size_t length = 0; length < bytes.size(); ++length) {
        error.clear();
        EXPECT_FALSE(readProject(std::string_view(bytes).substr(0, length), &error)) << length;
        EXPECT_NE(error, "") << length;
    }
    std::mt19937 random(11);
    for (int i = 0; i < 5000; ++i) {
        std::string s = bytes;
        s[random() % s.size()] = char(random());
        readProject(s, &error);
    }
}
