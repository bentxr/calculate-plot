// Figure files whose arguments are columns of tables and expressions over them: they draw what the same file with the
// values written in it draws.
#include "calculate-plot/calculate-plot.hpp"
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace cp = calculate_plot;

namespace {

const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

const std::vector<cp::Table>& tables() {
    static const std::vector<cp::Table> all = [] {
        const char* const text = "ra,flux,n,kind,when,ok,odd name\n"
                                 "1.5,10,1,star,2026-01-01,true,1\n"
                                 "2.5,100,2,galaxy,2026-01-02 12:30,false,2\n"
                                 "3.5,,,star,2026-01-04,,3\n"
                                 "4.5,1000,4,quasar,2026-01-08T01:02:03.25,true,4\n";
        cp::Table stars = cp::readText(text, cp::TextFormat(), nullptr);
        stars.name = "stars";
        cp::ExpressionError error;
        EXPECT_TRUE(stars.addSubset("bright", "flux > 50", &error)) << error.message;
        cp::Table other = cp::readText("x\n1\n2\n", cp::TextFormat(), nullptr);
        other.name = "other";
        return std::vector<cp::Table>{stars, other};
    }();
    return all;
}

std::string figure(const std::string& call) {
    return R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", )" + call + "}]}";
}
std::string column(const std::string& name, const std::string& more = "") { return R"({"$column": {"table": "stars", "column": ")" + name + "\"" + more + "}}"; }
std::string expression(const std::string& text, const std::string& more = "") {
    return R"({"$expr": {"table": "stars", "expression": ")" + text + "\"" + more + "}}";
}
const std::string kBright = R"(, "subset": "bright")";

// The two files draw the same, by every way of drawing
void expectSame(const std::string& referring, const std::string& written) {
    std::string error;
    const std::string png = cp::drawPng(referring, kFonts, &error, &tables());
    ASSERT_EQ(error, "") << referring;
    EXPECT_TRUE(png == cp::drawPng(written, kFonts, &error)) << referring;
    EXPECT_EQ(error, "");
    EXPECT_TRUE(cp::drawSvg(referring, kFonts, &error, &tables()) == cp::drawSvg(written, kFonts, &error)) << referring;
    EXPECT_EQ(cp::exportPython(referring, &error, &tables()), cp::exportPython(written, &error));
    // and with its values written in by the library
    const std::string values = cp::withTableValues(referring, tables(), &error);
    ASSERT_EQ(error, "") << referring;
    EXPECT_EQ(values.find("\"table\""), std::string::npos) << values;
    EXPECT_TRUE(png == cp::drawPng(values, kFonts, &error)) << values;
    EXPECT_TRUE(cp::drawSvg(values, kFonts, &error) == cp::drawSvg(written, kFonts, &error)) << values;
    EXPECT_EQ(cp::exportPython(values, &error), cp::exportPython(written, &error));
}

std::string refusal(const std::string& call, const std::vector<cp::Table>* given = &tables()) { return cp::checkFigure(figure(call), kFonts, given); }

}  // namespace

TEST(FigureTables, ColumnsOfEveryType) {
    expectSame(figure(R"("call": "plot", "args": [)" + column("ra") + ", " + column("odd name") + "]"), figure(R"("call": "plot", "args": [[1.5, 2.5, 3.5, 4.5], [1, 2, 3, 4]])"));
    // a missing number is a gap, and makes the whole numbers beside it real
    expectSame(figure(R"("call": "plot", "args": [)" + column("ra") + ", " + column("n") + R"(, "o-"])"),
               figure(R"("call": "plot", "args": [[1.5, 2.5, 3.5, 4.5], [1.0, 2.0, {"$float": "nan"}, 4.0], "o-"])"));
    expectSame(figure(R"("call": "pie", "args": [)" + column("ra") + R"(], "kwargs": {"labels": )" + column("kind") + "}"),
               figure(R"("call": "pie", "args": [[1.5, 2.5, 3.5, 4.5]], "kwargs": {"labels": ["star", "galaxy", "star", "quasar"]})"));
    expectSame(figure(R"("call": "plot", "args": [)" + column("when") + ", " + column("ra") + "]"),
               figure(R"("call": "plot", "args": [[{"$datetime": "2026-01-01T00:00:00"}, {"$datetime": "2026-01-02T12:30:00"}, {"$datetime": "2026-01-04T00:00:00"},
                      {"$datetime": "2026-01-08T01:02:03.250000"}], [1.5, 2.5, 3.5, 4.5]])"));
    expectSame(figure(R"("call": "fill_between", "args": [)" + column("ra") + ", " + column("odd name") + R"(], "kwargs": {"where": )" + column("ok") + "}"),
               figure(R"("call": "fill_between", "args": [[1.5, 2.5, 3.5, 4.5], [1, 2, 3, 4]], "kwargs": {"where": [true, false, false, true]})"));
    expectSame(figure(R"("call": "bar", "args": [)" + column("kind") + ", " + column("ra") + "]"),
               figure(R"("call": "bar", "args": [["star", "galaxy", "star", "quasar"], [1.5, 2.5, 3.5, 4.5]])"));
}

TEST(FigureTables, ExpressionsAndSubsets) {
    expectSame(figure(R"("call": "scatter", "args": [)" + column("ra", kBright) + ", " + expression("np.log10(flux)", kBright) + R"(], "kwargs": {"c": )" +
                      expression("index * 2.0", kBright) + R"(, "s": )" + expression("n * 10", kBright) + "}"),
               figure(R"("call": "scatter", "args": [[2.5, 4.5], [2.0, 3.0]], "kwargs": {"c": [2.0, 6.0], "s": [20, 40]})"));
    // a subset may be a condition written there; references may be inside lists and dictionaries
    expectSame(figure(R"("call": "boxplot", "args": [[)" + column("ra", R"(, "subset": "kind == 'star'")") + ", " + column("ra") + "]]"),
               figure(R"("call": "boxplot", "args": [[[1.5, 3.5], [1.5, 2.5, 3.5, 4.5]]])"));
}

TEST(FigureTables, WhatIsNotThereIsRefused) {
    const std::string plot = R"("call": "plot", "args": [)";
    EXPECT_EQ(refusal(plot + column("ra") + "]"), "");
    EXPECT_EQ(refusal(plot + column("ra") + "]", nullptr), "plot: there is no table 'stars'");
    EXPECT_EQ(refusal(plot + column("dec") + "]"), "plot: table 'stars' has no column 'dec'");
    EXPECT_EQ(refusal(plot + column("ra", R"(, "subset": "faint")") + "]"), "plot: table 'stars', subset faint: there is no column 'faint'");
    EXPECT_EQ(refusal(plot + expression("np.log(dec)") + "]"), "plot: table 'stars', expression np.log(dec): there is no column 'dec'");
    EXPECT_EQ(refusal(plot + column("ra", R"(, "subset": "ra")") + "]"), "plot: table 'stars', subset ra: a subset needs a condition, not a real number");
    EXPECT_EQ(refusal(plot + "[1, 2, 3, 4]" + R"(], "kwargs": {"label": )" + column("dec") + "}"), "plot label: table 'stars' has no column 'dec'");
    EXPECT_EQ(refusal(R"("call": "boxplot", "args": [[)" + column("ra") + ", " + column("dec") + "]]"), "boxplot: table 'stars' has no column 'dec'");
    // columns of different lengths are matplotlib's to refuse
    EXPECT_EQ(refusal(plot + column("ra") + ", " + column("ra", kBright) + "]"), refusal(plot + "[1.5, 2.5, 3.5, 4.5], [2.5, 4.5]]"));
    EXPECT_NE(refusal(plot + column("ra") + ", " + column("ra", kBright) + "]"), "");
}

TEST(FigureTables, WrongReferencesAreNoFigureFile) {
    const std::string plot = R"("call": "plot", "args": [)";
    const std::string columnForm = "plot: {\"$column\": ...} must be {\"table\": name, \"column\": name}, perhaps with \"subset\": a condition";
    const std::string expressionForm = "plot: {\"$expr\": ...} must be {\"table\": name, \"expression\": text}, perhaps with \"subset\": a condition";
    EXPECT_EQ(refusal(plot + R"({"$column": "ra"}])"), columnForm);
    EXPECT_EQ(refusal(plot + R"({"$column": {"table": "stars"}}])"), columnForm);
    EXPECT_EQ(refusal(plot + R"({"$column": {"table": "stars", "column": 1}}])"), columnForm);
    EXPECT_EQ(refusal(plot + column("ra", R"(, "rows": "bright")") + "]"), columnForm);
    EXPECT_EQ(refusal(plot + R"({"$expr": {"table": "stars", "column": "ra"}}])"), expressionForm);
}

// Rows that are the cells of a grid: a matrix, and the positions of its columns and rows
namespace {

std::string grid(const std::string& of, const std::string& more = "") { return R"({"$grid": {"table": "cells", "x": "a", "y": "b", )" + of + more + "}}"; }
std::string matrix(const std::string& data) { return R"({"$array": {"dtype": "float64", "data": )" + data + "}}"; }

// Two rows of three cells: one without a value, one not there, one twice, and rows that are nowhere on the grid
std::vector<cp::Table> cells() {
    cp::Table t = cp::readText("a,b,v,k,name\n30,0.5,3,7,p\n10,0.5,1,8,q\n20,0.5,,9,r\n10,2.5,4,1,s\n20,2.5,99,2,t\n20,2.5,5,3,u\n,2.5,77,4,v\n40,,78,5,w\n", cp::TextFormat(), nullptr);
    t.name = "cells";
    cp::ExpressionError error;
    EXPECT_TRUE(t.addSubset("left", "a < 25", &error)) << error.message;
    return {t};
}

}  // namespace

TEST(FigureTables, Grids) {
    const std::vector<cp::Table> given = cells();
    const auto same = [&](const std::string& referring, const std::string& written) {
        std::string error;
        const std::string png = cp::drawPng(figure(referring), kFonts, &error, &given);
        ASSERT_EQ(error, "") << referring;
        EXPECT_TRUE(png == cp::drawPng(figure(written), kFonts, &error)) << referring;
        EXPECT_EQ(error, "");
        EXPECT_EQ(cp::exportPython(figure(referring), &error, &given), cp::exportPython(figure(written), &error));
    };
    const std::string nan = R"({"$float": "nan"})", x = grid(R"("axis": "x")"), y = grid(R"("axis": "y")"), z = grid(R"("z": "v")");
    same(R"("call": "imshow", "args": [)" + z + "]", R"("call": "imshow", "args": [)" + matrix("[[1.0, " + nan + ", 3.0], [4.0, 5.0, " + nan + "]]") + "]");
    same(R"("call": "pcolormesh", "args": [)" + x + ", " + y + ", " + z + "]",
         R"("call": "pcolormesh", "args": [)" + matrix("[10.0, 20.0, 30.0]") + ", " + matrix("[0.5, 2.5]") + ", " + matrix("[[1.0, " + nan + ", 3.0], [4.0, 5.0, " + nan + "]]") + "]");
    same(R"("call": "contourf", "args": [)" + grid(R"("axis": "x")", R"(, "subset": "left")") + ", " + grid(R"("axis": "y")", R"(, "subset": "left")") + ", " + grid(R"("z": "k")", R"(, "subset": "left")") + "]",
         R"("call": "contourf", "args": [)" + matrix("[10.0, 20.0]") + ", " + matrix("[0.5, 2.5]") + ", " + matrix("[[8.0, 9.0], [1.0, 3.0]]") + "]");
}

// The places of each cell, as np.meshgrid gives them: what a surface of 3D axes takes
TEST(FigureTables, TheMeshOfAGrid) {
    std::string error;
    EXPECT_EQ(cp::tableValues(grid(R"("mesh": "x")"), cells(), &error), R"({"$array":{"dtype":"float64","data":[[10.0,20.0,30.0],[10.0,20.0,30.0]]}})");
    EXPECT_EQ(cp::tableValues(grid(R"("mesh": "y")", R"(, "subset": "left")"), cells(), &error), R"({"$array":{"dtype":"float64","data":[[0.5,0.5],[2.5,2.5]]}})");
    EXPECT_EQ(error, "");
}

// What a reference stands for, as a figure file writes it
TEST(FigureTables, ValuesOfAReference) {
    std::string error;
    EXPECT_EQ(cp::tableValues(column("n"), tables(), &error), R"([1.0,2.0,{"$float":"nan"},4.0])");
    EXPECT_EQ(cp::tableValues(expression("ra * 2", kBright), tables(), &error), "[5.0,9.0]");
    EXPECT_EQ(cp::tableValues(grid(R"("z": "v")", R"(, "subset": "left")"), cells(), &error), R"({"$array":{"dtype":"float64","data":[[1.0,{"$float":"nan"}],[4.0,5.0]]}})");
    EXPECT_EQ(error, "");
    EXPECT_EQ(cp::tableValues(column("dec"), tables(), &error), "");
    EXPECT_EQ(error, "table 'stars' has no column 'dec'");
    EXPECT_EQ(cp::tableValues("[1, 2]", tables(), &error), "");
    EXPECT_EQ(error, "the value refers to no table");
    EXPECT_EQ(cp::tableValues(R"({"$column": 1})", tables(), &error), "");
    EXPECT_NE(error, "");
}

TEST(FigureTables, GridsThatCannotBe) {
    const std::vector<cp::Table> given = cells();
    const auto why = [&](const std::string& value) { return refusal(R"("call": "imshow", "args": [)" + value + "]", &given); };
    EXPECT_EQ(why(grid(R"("z": "w")")), "imshow: table 'cells' has no column 'w'");
    EXPECT_EQ(why(grid(R"("z": "name")")), "imshow: table 'cells', column name: a grid is made of numbers, not of text");
    EXPECT_EQ(why(grid(R"("z": "v")", R"(, "subset": "a > 100")")), "imshow: table 'cells': no row has a place on the grid of a and b");
    const std::string form = "imshow: {\"$grid\": ...} must be {\"table\": name, \"x\": name, \"y\": name} with \"z\": name or \"axis\" or \"mesh\": \"x\" or \"y\", perhaps with \"subset\": a condition";
    EXPECT_EQ(why(grid(R"("axis": "z")")), form);
    EXPECT_EQ(why(grid(R"("axis": "x", "z": "v")")), form);
    EXPECT_EQ(why(grid(R"("axis": "x", "mesh": "x")")), form);
    EXPECT_EQ(why(grid(R"("mesh": "z")")), form);
    EXPECT_EQ(why(R"({"$grid": {"table": "cells", "x": "a", "z": "v"}})"), form);
    // positions that are not those of a grid would make one of mostly empty cells
    std::string scattered = "a,b,v\n";
    for (int i = 0; i < 3000; ++i) scattered += std::to_string(i) + "," + std::to_string(i) + ",1\n";
    std::vector<cp::Table> many = {cp::readText(scattered, cp::TextFormat(), nullptr)};
    many[0].name = "cells";
    EXPECT_EQ(refusal(R"("call": "imshow", "args": [)" + grid(R"("z": "v")") + "]", &many), "imshow: table 'cells': a grid of a and b would have 3000 x 3000 cells, more than 4000000");
}

// The file keeps its references when it is edited or a gesture moves its view
std::string fit(const std::string& x, const std::string& y, const std::string& degree = "1") {
    const std::string start = R"({"$fit": {"x": )" + x + R"(, "y": )" + y + R"(, "degree": )" + degree + R"(, "axis": )";
    return start + R"("x"}}, )" + start + R"("y"}})";
}

TEST(FigureTables, Fits) {
    // the rows without a flux are left out, and those of a subset can be chosen
    const std::string plot = R"("call": "plot", "args": [)", png = R"(], "kwargs": {"color": "C1"})";
    std::string error;
    const std::string y = fit(column("ra"), expression("np.log10(flux)")).substr(fit(column("ra"), expression("np.log10(flux)")).find("}}, {") + 4);
    const auto made = cp::fitOf(y, tables(), &error);
    ASSERT_TRUE(made) << error;
    EXPECT_EQ(made->points, 3u);
    ASSERT_EQ(made->coefficients.size(), 2u);
    // (1.5, 1), (2.5, 2), (4.5, 3): their mean is (17/6, 2), and the line's slope 9/14
    EXPECT_NEAR(made->coefficients[0], 9 / 14., 1e-14);
    EXPECT_NEAR(made->coefficients[1], 2 - 9 / 14. * 17 / 6., 1e-14);
    const std::string values = cp::tableValues(y, tables(), &error);
    EXPECT_EQ(values.rfind(R"({"$array":{"dtype":"float64","data":[)", 0), 0u) << values;
    expectSame(figure(plot + fit(column("ra"), column("n")) + png), cp::withTableValues(figure(plot + fit(column("ra"), column("n")) + png), tables(), &error));
    // typed numbers, of which some are missing
    expectSame(figure(plot + fit("[0, 1, null, 4]", "[1, 3, 5, 8]") + png), figure(plot + fit("[0, 1, 4]", R"({"$array": {"dtype": "float64", "data": [1, 3, 8]}})") + png));
}

TEST(FigureTables, FitsThatCannotBe) {
    const std::string plot = R"("call": "plot", "args": [)";
    EXPECT_EQ(refusal(plot + fit(column("ra"), column("n")) + "]"), "");
    EXPECT_EQ(refusal(plot + fit(column("ra"), column("dec")) + "]"), "plot: table 'stars' has no column 'dec'");
    EXPECT_EQ(refusal(plot + fit(column("when"), column("n")) + "]"), "plot: a fit is made of lists of numbers, not of text, times or anything else");
    EXPECT_EQ(refusal(plot + fit(column("ra"), column("n", kBright)) + "]"), "plot: a fit needs as many x as y, not 4 and 2");
    EXPECT_EQ(refusal(plot + fit("[]", "[]") + "]"), "plot: there is no point to fit");
    const std::string form = R"(plot: {"$fit": ...} must be {"x": the points' x, "y": their y, "degree": 0 to 20, "axis": "x" or "y"}, and nothing else)";
    for (const char* degree : {"-1", "21", "1.5", "\"1\""}) EXPECT_EQ(refusal(plot + fit("[1]", "[1]", degree) + "]"), form) << degree;
    EXPECT_EQ(refusal(plot + R"({"$fit": {"x": [1], "y": [1], "degree": 1}}])"), form);
    EXPECT_EQ(refusal(plot + R"({"$fit": 1}])"), form);
    std::string error;
    EXPECT_FALSE(cp::fitOf("[1]", tables(), &error));
    EXPECT_EQ(error, "the value is no fit");
}

TEST(FigureTables, EditsFindWhatIsFitted) {
    const std::string file = figure(R"("call": "plot", "args": [)" + fit(column("ra", kBright), expression("n * 2", kBright)) + "]");
    std::string error;
    EXPECT_EQ(cp::figureTables(file, &error), std::vector<std::string>{"stars"});
    const std::vector<std::string> columns = cp::figureColumns(file, tables()[0], &error);
    EXPECT_NE(std::find(columns.begin(), columns.end(), "ra"), columns.end());
    EXPECT_NE(std::find(columns.begin(), columns.end(), "n"), columns.end());
    const std::string renamed = cp::renameTable(file, "stars", "suns", &error);
    EXPECT_EQ(renamed.find("\"stars\""), std::string::npos) << renamed;
    EXPECT_NE(renamed.find(R"("$fit")"), std::string::npos);
    EXPECT_EQ(cp::removeTable(file, "stars", &error).find("$fit"), std::string::npos);
}

TEST(FigureTables, EditsKeepTheReferences) {
    const std::string file = figure(R"("call": "plot", "args": [)" + column("ra") + ", " + column("odd name") + "]");
    std::string error;
    const std::string edited = cp::setKeyword(file, 1, "color", "\"red\"", {}, &error);
    EXPECT_EQ(error, "");
    EXPECT_NE(edited.find("$column"), std::string::npos);
    cp::Canvas canvas;
    canvas.width = 640, canvas.height = 480;
    cp::Gesture pan;
    pan.fromX = 300, pan.fromY = 200, pan.toX = 350, pan.toY = 220;
    const std::string moved = cp::navigate(file, canvas, pan, kFonts, &error, &tables());
    EXPECT_EQ(error, "");
    EXPECT_NE(moved.find("$column"), std::string::npos);
    EXPECT_NE(moved.find("set_xlim"), std::string::npos);
    EXPECT_EQ(cp::pointerTexts(file, canvas, {{300, 200}}, kFonts, &error, &tables()).size(), 1u);
    EXPECT_EQ(cp::drawCanvas(file, canvas, kFonts, &error, &tables()).width, 640);
    EXPECT_EQ(cp::axesNames(file, kFonts, &error, &tables()), std::vector<std::string>{"ax"});
}

TEST(FigureTables, WithTheirValuesWrittenIn) {
    std::string error = "old";
    // a file without references comes back byte for byte, spaces and all
    const std::string plain = "{ \"version\": 1,\n  \"calls\": [ {\"call\": \"plot\", \"args\": [[1, 2.50, 3]]} ] }\n";
    EXPECT_EQ(cp::withTableValues(plain, tables(), &error), plain);
    EXPECT_EQ(error, "");
    // two tables, infinities, a block and a hidden call: no reference is left
    const std::string other = R"({"$expr": {"table": "other", "expression": "(x - 1) ** -1.0"}})";
    const std::string file = R"({"version": 1, "calls": [{"call": "rc_context", "args": [{"$dict": {"lines.linewidth": 3}}], "calls": [
        {"call": "plot", "args": [)" + column("ra", kBright) + ", " + other + R"(]}]},
        {"call": "plot", "hidden": true, "args": [)" + column("ra") + R"(]}, {"call": "title", "args": [)" + std::string("\"a \\\"table\\\" of 1.50\"") + "]}]}";
    const std::string values = cp::withTableValues(file, tables(), &error);
    ASSERT_EQ(error, "");
    EXPECT_NE(values.find(R"([[2.5,4.5],[{"$float":"inf"},1.0]])"), std::string::npos) << values;
    EXPECT_NE(values.find(R"([[1.5,2.5,3.5,4.5]])"), std::string::npos) << values;
    EXPECT_NE(values.find("a \\\"table\\\" of 1.50"), std::string::npos) << values;
    EXPECT_TRUE(cp::figureTables(values, &error).empty());
    EXPECT_TRUE(cp::drawPng(file, kFonts, &error, &tables()) == cp::drawPng(values, kFonts, &error));
    // what is not there is refused as when it is drawn
    EXPECT_EQ(cp::withTableValues(figure(R"("call": "plot", "args": [)" + column("dec") + "]"), tables(), &error), "");
    EXPECT_EQ(error, "plot: table 'stars' has no column 'dec'");
    EXPECT_EQ(cp::withTableValues(figure(R"("call": "plot", "args": [)" + column("ra") + "]"), {}, &error), "");
    EXPECT_EQ(error, "plot: there is no table 'stars'");
    EXPECT_EQ(cp::withTableValues("{", tables(), &error), "");
    EXPECT_NE(error, "");
}

// Ten times the rows take about ten times as long, not a hundred. (No limit in seconds: the machine may be busy.)
TEST(FigureTables, AMillionRowsAreWrittenInSoon) {
    const auto seconds = [](int rows) {
        cp::Table many;
        many.name = "many";
        std::string error;
        for (const char* name : {"a", "b"}) {
            cp::Column c(cp::ColumnType::Real);
            for (int i = 0; i < rows; ++i) c.appendReal((i * 7919LL % 1000003) / 7.0);
            EXPECT_TRUE(many.addColumn(name, c, &error)) << error;
        }
        const std::string file = figure(R"("call": "plot", "args": [{"$column": {"table": "many", "column": "a"}}, {"$column": {"table": "many", "column": "b"}}])");
        const auto started = std::chrono::steady_clock::now();
        const std::string values = cp::withTableValues(file, {many}, &error);
        const double took = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();
        EXPECT_EQ(error, "");
        EXPECT_GT(values.size(), std::size_t(rows) * 20);
        return took;
    };
    const double few = seconds(100000), many = seconds(1000000), again = seconds(100000);
    EXPECT_LT(many, 40 * std::max(few, again));
    std::cout << "a million rows of two columns: " << many << " s, a hundred thousand: " << few << " s\n";
}
