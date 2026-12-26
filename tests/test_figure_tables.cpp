// Figure files whose arguments are columns of tables and expressions over them: they draw what the same file with the
// values written in it draws.
#include "calculate-plot/calculate-plot.hpp"
#include "calculate-plot/tables.hpp"

#include <gtest/gtest.h>

#include <cmath>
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

// The file keeps its references when it is edited or a gesture moves its view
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
