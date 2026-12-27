// Scripts of figures that refer to tables: their text, and that matplotlib draws with them what the library draws.
// The cases' scripts and CSV files are in tests/table_scripts/<case>; tools/oracle/make_table_scripts.py writes them with this
// program (CALCULATE_PLOT_WRITE_SCRIPTS=1), runs them and keeps matplotlib's image, ref.png.
#include "calculate-plot/calculate-plot.hpp"
#include "png/png.hpp"
#include "tables/zip.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace cp = calculate_plot;
namespace fs = std::filesystem;

namespace {

const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

std::string column(const std::string& name, const std::string& subset = "", const std::string& table = "stars") {
    return R"({"$column": {"table": ")" + table + R"(", "column": ")" + name + (subset.empty() ? "" : R"(", "subset": ")" + subset) + "\"}}";
}
std::string expression(const std::string& text, const std::string& subset = "", const std::string& table = "stars") {
    return R"({"$expr": {"table": ")" + table + R"(", "expression": ")" + text + (subset.empty() ? "" : R"(", "subset": ")" + subset) + "\"}}";
}
std::string figure(const std::vector<std::string>& calls) {
    std::string out = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]})";
    for (const std::string& c : calls) out += R"(, {"on": "ax", "call": )" + c + "}";
    return out + "]}";
}

cp::Table table(const std::string& name, const std::string& csv, const std::vector<std::pair<std::string, std::string>>& subsets = {}) {
    cp::Table t = cp::readText(csv, cp::TextFormat(), nullptr);
    t.name = name;
    for (const auto& [subset, condition] : subsets) {
        cp::ExpressionError error;
        EXPECT_TRUE(t.addSubset(subset, condition, &error)) << error.message;
    }
    return t;
}

const char* const kStars = "ra,flux,n,kind,when,ok,odd name\n"
                           "1.5,10,1,star,2026-01-01,true,1\n"
                           "2.5,100,2,galaxy,2026-01-02 12:30,false,2\n"
                           "3.5,,,star,2026-01-04,,3\n"
                           "4.5,1000,4,,2026-01-08T01:02:03.25,true,4\n"
                           "5.5,nan,5,star,2026-01-09,false,5\n"
                           "6.5,40,3,quasar,2026-01-11,true,6\n";

struct Case {
    std::string name, figure;
    std::vector<cp::Table> tables;
};

std::vector<Case> cases() {
    std::vector<Case> all;
    all.push_back({"columns",
                   figure({R"("plot", "args": [)" + column("when") + ", " + column("ra") + R"(, "o-"])", R"("plot", "args": [)" + column("when") + ", " + column("n") + R"(, "s-"])",
                           R"("scatter", "args": [)" + column("when") + ", " + column("odd name") + "]",
                           R"("fill_between", "args": [)" + column("when") + ", " + column("ra") + R"(], "kwargs": {"where": )" + column("ok") + R"(, "alpha": 0.2})"}),
                   {table("stars", kStars)}});
    all.push_back({"subsets",
                   figure({R"("scatter", "args": [)" + column("ra", "bright") + ", " + expression("np.log10(flux)", "bright") + R"(], "kwargs": {"c": )" + expression("index * 2.0", "bright") +
                               R"(, "s": )" + expression("n * 30", "bright") + "}",
                           R"("scatter", "args": [)" + column("ra", "faint") + ", " + expression("0.5", "faint") + R"(], "kwargs": {"marker": "x"})",
                           R"("scatter", "args": [)" + column("ra", "kind == 'star' or n > 4") + ", " + expression("n / 2", "kind == 'star' or n > 4") + R"(], "kwargs": {"marker": "+"})",
                           R"("plot", "args": [)" + column("ra", "inside") + ", " + column("n", "inside") + "]", R"("plot", "args": [)" + column("ra", "picked") + ", " + column("ra", "picked") + "]"}),
                   {[] {
                       cp::Table t = table("stars", kStars, {{"bright", "flux > 50"}, {"faint", "not bright and 1 < ra < 7"},
                                                             {"inside", "Path([(0, 0), (7, 0), (7, 4.5), (0, 4.5)]).contains_points(np.column_stack((ra, n)))"}});
                       cp::ExpressionError error;
                       EXPECT_TRUE(t.addSubset("picked", std::vector<bool>{false, true, false, false, true, true}, &error));
                       return t;
                   }()}});
    all.push_back({"texts",
                   figure({R"("pie", "args": [)" + column("odd name") + R"(], "kwargs": {"labels": )" + expression("np.where(ok, kind + '!', kind)") + "}"}),
                   {table("stars", kStars)}});
    const auto grid = [](const std::string& of, const std::string& subset = "") {
        return R"({"$grid": {"table": "cells", "x": "a", "y": "b", )" + of + (subset.empty() ? "" : R"(, "subset": ")" + subset + "\"") + "}}";
    };
    std::string cells = "a,b,v,n,hot\n,3,1,1,true\n12,,1,1,true\n";  // (rows without a place)
    for (int i = 0; i < 48; ++i) {
        const int at = i * 29 % 48, x = at % 8, y = at / 8;
        cells += std::to_string(x * 2 + 10) + "," + std::to_string(y) + ".5," + (at == 20 ? "" : std::to_string((x - 3) * (x - 3) + y * y * 2) + ".25") + "," + std::to_string(at) + "," + (at % 3 ? "true" : "false") + "\n";
    }
    all.push_back({"grids",
                   figure({R"("pcolormesh", "args": [)" + grid(R"("axis": "x")") + ", " + grid(R"("axis": "y")") + ", " + grid(R"("z": "v")") + "]",
                           R"("contour", "args": [)" + grid(R"("axis": "x")", "n < 32") + ", " + grid(R"("axis": "y")", "n < 32") + ", " + grid(R"("z": "n")", "n < 32") + R"(], "kwargs": {"colors": "white"})",
                           R"("imshow", "args": [)" + grid(R"("z": "hot")") + R"(], "kwargs": {"extent": [30, 45, 0, 6], "origin": "lower"})", R"("set_xlim", "args": [8, 46])"}),
                   {table("cells", cells + "10,0.5,8,0,true\n")}});  // (a cell twice: the last counts)
    all.push_back({"surface",
                   R"({"version": 1, "calls": [{"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"projection": "3d"}}}, "as": ["fig", "ax"]}, {"on": "ax", "call": "plot_surface", "args": [)" +
                       grid(R"("mesh": "x")") + ", " + grid(R"("mesh": "y")") + ", " + grid(R"("z": "n")") + R"(], "kwargs": {"cmap": "viridis"}}]})",
                   {table("cells", cells)}});
    const auto fit = [](const std::string& x, const std::string& y, int degree) {
        const std::string of = R"({"$fit": {"x": )" + x + R"(, "y": )" + y + R"(, "degree": )" + std::to_string(degree) + R"(, "axis": )";
        return of + R"("x"}}, )" + of + R"("y"}})";
    };
    all.push_back({"fits",
                   figure({R"("scatter", "args": [)" + column("ra") + ", " + column("n") + "]", R"("plot", "args": [)" + fit(column("ra"), column("n"), 1) + "]",
                           R"("plot", "args": [)" + fit(column("ra", "n > 1"), expression("np.log10(flux)", "n > 1"), 2) + R"(], "kwargs": {"linestyle": "--"})",
                           R"("plot", "args": [)" + fit("[1.5, 3, 4, null, 6]", "[1, 1.5, 0.5, 3, 2]", 3) + "]"}),
                   {table("stars", kStars)}});
    // what an editor makes: settings, panels, a layer coloured by a derived column and its bar, a subset with an outline, a
    // shape, and another table in the other panel
    all.push_back({"editor",
                   R"({"version": 1, "rc": {"axes.grid": true, "lines.linewidth": 2.5}, "calls": [{"call": "subplots", "args": [1, 2], "kwargs": {"layout": "constrained"}, "as": ["fig", "axs"]},)"
                   R"({"on": "axs[0]", "call": "scatter", "args": [)" + column("ra") + ", " + column("n") + R"(], "kwargs": {"c": )" + column("size") + R"(, "cmap": "magma_r"}, "as": "scatter1"},)"
                   R"({"on": "fig", "call": "colorbar", "args": [{"$ref": "scatter1"}], "kwargs": {"ax": {"$ref": "axs[0]"}, "label": "size"}},)"
                   R"({"on": "patheffects", "call": "withStroke", "kwargs": {"linewidth": 6, "foreground": "C1"}, "as": "outline"},)"
                   R"({"on": "axs[0]", "call": "plot", "args": [)" + column("ra", "large") + ", " + expression("size / 10", "large") + R"(], "kwargs": {"path_effects": [{"$ref": "outline"}]}},)"
                   R"({"on": "mpatches", "call": "Rectangle", "args": [[2, 1], 1.5, 2], "kwargs": {"fill": false}, "as": "rectangle1"}, {"on": "axs[0]", "call": "add_patch", "args": [{"$ref": "rectangle1"}]},)"
                   R"({"on": "axs[1]", "call": "hist", "args": [)" + column("x", "", "other") + "]}]}",
                   {[] {
                        cp::Table t = table("stars", kStars);
                        cp::ExpressionError error;
                        EXPECT_TRUE(t.addDerivedColumn("size", "n * 10 + ra", &error)) << error.message;
                        EXPECT_TRUE(t.addSubset("large", "size > 20", &error)) << error.message;
                        return t;
                    }(),
                    table("other", "x\n1\n2\n2\n4\n")}});
    all.push_back({"two_tables",
                   figure({R"("boxplot", "args": [[)" + column("x", "", "first table") + ", " + column("x", "", "second") + ", " + column("fig", "", "second") + "]]",
                           R"("plot", "args": [)" + expression("np.arcsin(np.sin(x))", "", "second") + "]"}),
                   {table("first table", "x\n1\n2\n4\n"), table("second", "x,fig\n1,2\n5,6\n7,8\n3,0\n")}});
    return all;
}

fs::path place(const Case& c) { return fs::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/table_scripts" / c.name; }

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

void expectFile(const fs::path& path, const std::string& bytes) {
    if (std::getenv("CALCULATE_PLOT_WRITE_SCRIPTS")) {
        fs::create_directories(path.parent_path());
        std::ofstream(path, std::ios::binary) << bytes;
    }
    EXPECT_EQ(readFile(path), bytes) << path;
}

// The lines a script has for the data and the calls, without what every script begins and ends with
std::string body(const std::string& script) {
    const std::string before = "locale.setlocale(locale.LC_CTYPE, \"C\")\n\n", after = "\nif __name__";
    const std::size_t begin = script.find(before);
    if (begin == script.npos) return script;
    return script.substr(begin + before.size(), script.rfind(after) - begin - before.size());
}

// How the script writes an expression over the stars, as plot's only argument, after the lines for its columns
std::string written(const std::string& text, const std::string& subset = "", const cp::Table& of = table("stars", kStars, {{"bright", "flux > 50"}})) {
    std::string error;
    const std::string all = body(cp::exportScript(figure({R"("plot", "args": [)" + expression(text, subset) + "]"}), {of}, cp::TableData::Beside, &error).text);
    EXPECT_EQ(error, "") << text;
    const std::size_t plot = all.rfind("ax.plot(");
    return plot == all.npos ? all : all.substr(plot + 8, all.size() - plot - 10);
}

}  // namespace

TEST(TableScripts, AreTheOnesThatMatplotlibRan) {
    for (const Case& c : cases()) {
        std::string error;
        const cp::Script beside = cp::exportScript(c.figure, c.tables, cp::TableData::Beside, &error);
        ASSERT_EQ(error, "") << c.name;
        expectFile(place(c) / "beside.py", beside.text);
        EXPECT_FALSE(beside.files.empty());
        for (const cp::ScriptFile& f : beside.files) expectFile(place(c) / f.name, f.bytes);
        const cp::Script alone = cp::exportScript(c.figure, c.tables, cp::TableData::Inline, &error);
        ASSERT_EQ(error, "") << c.name;
        expectFile(place(c) / "inline.py", alone.text);
        EXPECT_TRUE(alone.files.empty());
    }
}

TEST(TableScripts, MatplotlibDrawsTheSame) {
    for (const Case& c : cases()) {
        std::string error;
        const std::string png = cp::drawPng(c.figure, kFonts, &error, &c.tables);
        ASSERT_EQ(error, "") << c.name;
        const auto got = cp::png::decodePng(png, &error);
        ASSERT_TRUE(got.has_value()) << c.name << ": " << error;
        const auto want = cp::png::decodePng(readFile(place(c) / "ref.png"), &error);
        ASSERT_TRUE(want.has_value()) << c.name << ": " << error;
        EXPECT_TRUE(got->width == want->width && got->height == want->height && got->rgba == want->rgba) << c.name;
    }
}

TEST(TableScripts, ExpressionsAsNumPyWritesThem) {
    EXPECT_EQ(written("np.log10( ra )*2"), "np.log10( ra )*2");
    EXPECT_EQ(written("col('odd name') + 1"), "odd_name + 1");
    EXPECT_EQ(written("ra > 2 and not ok"), "((ra > 2) & (~(ok))) & ~ok_missing");
    EXPECT_EQ(written("1 < ra <= odd"
                      "_ + 1", "", table("stars", "ra,odd_\n1,2\n")), "(1 < ra) & (ra <= (odd_ + 1))");
    EXPECT_EQ(written("ra < 2 or ra > 3 or ra == 2.5"), "(ra < 2) | (ra > 3) | (ra == 2.5)");
    EXPECT_EQ(written("when > '2026-01-02 12:30+01:00'"), "when > np.datetime64('2026-01-02T11:30:00', 'ns')");
    EXPECT_EQ(written("'2026-01-02' < when <= '2026-01-05'"),
              "(np.datetime64('2026-01-02', 'ns') < when) & (when <= np.datetime64('2026-01-05', 'ns'))");
    EXPECT_EQ(written("col('mag 0.9 zZ') + 1", "", table("stars", "mag 0.9 zZ\n1\n")), "mag_0_9_zZ + 1");
    EXPECT_EQ(written("index % 2"), "index % 2");
    EXPECT_EQ(written("2 * 3"), "np.full(len(stars['ra']), 2 * 3)");
    EXPECT_EQ(written("ra", "bright"), "ra[bright]");
    EXPECT_EQ(written("-ra", "ra > 2"), "(-ra)[ra > 2]");
}

// A row where a column is missing is missing in the result, whatever NumPy makes of what the array holds there
TEST(TableScripts, MissingRows) {
    EXPECT_EQ(written("flux * 2 - np.sqrt(flux)"), "flux * 2 - np.sqrt(flux)");  // (NaN stays NaN)
    EXPECT_EQ(written("flux ** 0"), "np.where(flux_missing, np.nan, flux ** 0)");
    EXPECT_EQ(written("n + 1"), "np.where(n_missing, np.nan, n + 1)");
    EXPECT_EQ(written("n + flux"), "np.where(n_missing | flux_missing, np.nan, n + flux)");
    EXPECT_EQ(written("n + 1", "n > 1"), "(n + 1)[(n > 1) & ~n_missing]");  // no missing one is left
    EXPECT_EQ(written("flux > 20"), "flux > 20");  // (false of NaN)
    EXPECT_EQ(written("flux != 20"), "(flux != 20) & ~flux_missing");
    EXPECT_EQ(written("~bright"), "(~bright) & ~flux_missing");
    EXPECT_EQ(written("(flux > 20) & 1"), "np.where(flux_missing, np.nan, (flux > 20) & 1)");  // a whole number, not a condition
    EXPECT_EQ(written("np.isnan(flux)"), "np.isnan(flux) & ~flux_missing");
    EXPECT_EQ(written("np.where(ok, ra, flux)"), "np.where(ok_missing | np.where(ok, False, flux_missing), np.nan, np.where(ok, ra, flux))");
    EXPECT_EQ(written("2 ** (n - 1)"), "np.where(n_missing, np.nan, 2 ** (np.where(n_missing, 0, n - 1)))");
}

TEST(TableScripts, NamesDoNotCollide) {
    // "fig" and "np" mean something else in the script, "x" is in both tables, "__name__" is Python's
    cp::Table a = table("a", "fig,np,x,for,__name__,stars_x\n1,2,3,4,5,6\n"), b = table("stars", "x,\xce\x94m,a.csv\n1,2,3\n");
    std::string error;
    const std::string script = body(cp::exportScript(figure({R"("boxplot", "args": [[)" + column("fig", "", "a") + ", " + column("np", "", "a") + ", " + column("x", "", "a") + ", " + column("for", "", "a") +
                                                             ", " + column("__name__", "", "a") + ", " + column("stars_x", "", "a") + ", " + column("x") + ", " + column("\xce\x94m") + "]]"}),
                                                     {a, b}, cp::TableData::Inline, &error).text);
    EXPECT_EQ(error, "");
    EXPECT_NE(script.find("ax.boxplot([a_fig, a_np, x, a_for, name, stars_x, stars_x_2, m])"), script.npos) << script;
}

TEST(TableScripts, FilesHavePlainNames) {
    std::vector<cp::Table> tables;
    std::string call = R"("boxplot", "args": [[)";
    for (const char* name : {"../a b", "A_B", "\xc3\xa9", "", "a:b"}) {
        tables.push_back(table(name, "x\n1\n"));
        call += (tables.size() > 1 ? ", " : "") + column("x", "", name);
    }
    std::string error, names;
    for (const auto& f : cp::exportScript(figure({call + "]]"}), tables, cp::TableData::Beside, &error).files) names += f.name + "|";
    EXPECT_EQ(error, "");
    EXPECT_EQ(names, "a_b.csv|A_B_2.csv|table.csv|table_2.csv|a_b_3.csv|");  // (also where capitals do not count)
}

TEST(TableScripts, WhatCannotBeDrawnIsRefused) {
    const std::vector<cp::Table> tables = {table("stars", kStars)};
    std::string error;
    const std::string wrong = figure({R"("plot", "args": [)" + column("dec") + "]"});
    EXPECT_EQ(cp::exportScript(wrong, tables, cp::TableData::Beside, &error).text, "");
    EXPECT_EQ(error, "plot: table 'stars' has no column 'dec'");
    // without references it is exportPython's
    const std::string plain = figure({R"("plot", "args": [[1, 2]])"});
    const cp::Script script = cp::exportScript(plain, tables, cp::TableData::Beside, &error);
    EXPECT_EQ(error, "");
    EXPECT_EQ(script.text, cp::exportPython(plain, &error));
    EXPECT_TRUE(script.files.empty());
}

// Python's csv refuses a field of more than 131072 bytes unless it is told otherwise
TEST(TableScripts, LongFields) {
    for (const std::size_t length : {131072, 131073}) {
        std::string error;
        const std::string script = cp::exportScript(figure({R"("pie", "args": [)" + column("x") + R"(], "kwargs": {"labels": )" + column("name") + "}"}),
                                                    {table("stars", "x,name\n1," + std::string(length, 'a') + "\n")}, cp::TableData::Beside, &error).text;
        EXPECT_EQ(error, "");
        EXPECT_EQ(script.find("csv.field_size_limit") != script.npos, length > 131072) << length;
    }
}

// An empty text that is not missing cannot be told from a missing one in a CSV file
TEST(TableScripts, EmptyTextsAreNotMissing) {
    cp::Column c(cp::ColumnType::Text);
    c.appendText("");
    c.appendMissing();
    cp::Table t;
    std::string error;
    ASSERT_TRUE(t.addColumn("s", c, &error));
    t.name = "stars";
    const std::string script = body(cp::exportScript(figure({R"("plot", "args": [)" + expression("s == ''") + "]"}), {t}, cp::TableData::Beside, &error).text);
    EXPECT_NE(script.find("s_missing = np.isin(np.arange(len(stars['s'])), [1])"), script.npos) << script;
}

// One file with the script and what it reads
TEST(TableScripts, AnArchiveHasTheScriptAndItsTables) {
    const Case c = cases().back();
    std::string error, inside;
    const cp::Script script = cp::exportScript(c.figure, c.tables, cp::TableData::Beside, &error);
    ASSERT_EQ(script.files.size(), 2u) << error;
    const std::string archive = cp::scriptArchive(script, "figure.py", &error);
    EXPECT_EQ(error, "");
    cp::tables::ZipReader reader;
    ASSERT_TRUE(reader.open(archive, &error)) << error;
    ASSERT_TRUE(reader.read("figure.py", &inside, &error)) << error;
    EXPECT_EQ(inside, script.text);
    for (const cp::ScriptFile& file : script.files) {
        ASSERT_TRUE(reader.read(file.name, &inside, &error)) << file.name << " " << error;
        EXPECT_EQ(inside, file.bytes);
    }
}
