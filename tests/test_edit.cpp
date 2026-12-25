// Editing a figure file through the public API (the app's editor changes the document only this way): the calls
// it holds, a keyword or an argument set or removed, a call appended or removed. Everything not edited keeps its
// exact text (a float 3.0 stays a float, 1e-05 stays as written).
#include "calculate-plot/calculate-plot.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace cp = calculate_plot;

namespace {

const std::string kFigure =
    R"({"version": 1, "style": "ggplot", "calls": [{"call": "subplots", "as": ["fig", "ax"]},)"
    R"( {"on": "ax", "call": "plot", "args": [[0, 1.0, 2], [1e-05, 3.0, 2]], "kwargs": {"c": "C1", "linewidth": 2.50}, "as": "line"},)"
    R"( {"on": "ax", "call": "set_title", "args": ["Squares"]}]})";

}  // namespace

TEST(Edit, TheCallsOfAFigure) {
    std::string error;
    const auto calls = cp::figureCalls(kFigure, &error);
    ASSERT_EQ(error, "");
    ASSERT_EQ(calls.size(), 3u);
    EXPECT_EQ(calls[0].on, "");
    EXPECT_EQ(calls[0].method, "subplots");
    EXPECT_EQ(calls[0].as, (std::vector<std::string>{"fig", "ax"}));
    EXPECT_EQ(calls[1].on, "ax");
    EXPECT_EQ(calls[1].method, "plot");
    EXPECT_EQ(calls[1].as, (std::vector<std::string>{"line"}));
    EXPECT_EQ(calls[1].keywords, (std::vector<std::pair<std::string, std::string>>{{"c", "\"C1\""}, {"linewidth", "2.50"}}));
    EXPECT_EQ(calls[1].arguments, (std::vector<std::string>{"[0,1.0,2]", "[1e-05,3.0,2]"}));
    EXPECT_TRUE(cp::figureCalls("{", &error).empty());
    EXPECT_NE(error, "");
}

TEST(Edit, AKeywordIsSetReplacingItsAliasesAndKeepingTheRest) {
    std::string error;
    // color replaces c (an alias of the same property), in its place
    const std::string edited = cp::setKeyword(kFigure, 1, "color", R"("#ff0000")", {"c"}, &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(edited,
              R"({"version":1,"style":"ggplot","calls":[{"call":"subplots","as":["fig","ax"]},)"
              R"({"on":"ax","call":"plot","args":[[0,1.0,2],[1e-05,3.0,2]],"kwargs":{"color":"#ff0000","linewidth":2.50},"as":"line"},)"
              R"({"on":"ax","call":"set_title","args":["Squares"]}]})");
    // a new keyword goes last; a call without keywords gets them
    const std::string titled = cp::setKeyword(kFigure, 2, "fontsize", "14", {}, &error);
    ASSERT_EQ(error, "");
    EXPECT_NE(titled.find(R"({"on":"ax","call":"set_title","args":["Squares"],"kwargs":{"fontsize":14}})"), std::string::npos) << titled;
    // removing (no value) drops it and its aliases
    const std::string plain = cp::setKeyword(kFigure, 1, "color", "", {"c"}, &error);
    ASSERT_EQ(error, "");
    EXPECT_NE(plain.find(R"("kwargs":{"linewidth":2.50})"), std::string::npos) << plain;
}

TEST(Edit, AnArgumentIsSetOrAppended) {
    std::string error;
    const std::string edited = cp::setArgument(kFigure, 2, 0, R"("Cubes")", &error);
    ASSERT_EQ(error, "");
    EXPECT_NE(edited.find(R"({"on":"ax","call":"set_title","args":["Cubes"]})"), std::string::npos) << edited;
    const std::string more = cp::setArgument(kFigure, 1, 2, R"("o-")", &error);  // one past the end: appended
    ASSERT_EQ(error, "");
    EXPECT_NE(more.find(R"("args":[[0,1.0,2],[1e-05,3.0,2],"o-"])"), std::string::npos) << more;
    EXPECT_EQ(cp::setArgument(kFigure, 1, 4, "1", &error), "");
    EXPECT_EQ(error, "call 1 has 2 arguments: argument 4 cannot be set");
}

TEST(Edit, CallsAreAppendedAndRemoved) {
    std::string error;
    const std::string grid = cp::appendCall(kFigure, R"({"on": "ax", "call": "grid", "args": [true]})", &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(cp::figureCalls(grid, &error).size(), 4u);
    EXPECT_NE(grid.find(R"({"on":"ax","call":"grid","args":[true]}]})"), std::string::npos) << grid;
    const std::string removed = cp::removeCall(grid, 2, &error);
    ASSERT_EQ(error, "");
    const auto calls = cp::figureCalls(removed, &error);
    ASSERT_EQ(calls.size(), 3u);
    EXPECT_EQ(calls[2].method, "grid");
}

TEST(Edit, WhatWouldNotBeAFigureFileIsRefused) {
    std::string error;
    EXPECT_EQ(cp::setKeyword(kFigure, 7, "color", "1", {}, &error), "");
    EXPECT_EQ(error, "the figure file has no call 7");
    EXPECT_EQ(cp::setKeyword(kFigure, 1, "color", "[1, ", {}, &error), "");
    EXPECT_NE(error.find("not valid JSON"), std::string::npos) << error;
    EXPECT_EQ(cp::appendCall(kFigure, R"({"call": 3})", &error), "");
    EXPECT_NE(error, "");
    EXPECT_EQ(cp::removeCall(kFigure, 0, &error), "");  // the names it made are used later
    EXPECT_NE(error, "");
}

// The Axes an editor can target, by the names the file gives them, in the figure's order.
TEST(Edit, TheNamesOfTheAxes) {
    std::string error;
    const std::string grid = R"({"version": 1, "calls": [{"call": "subplots", "args": [2, 2], "as": ["fig", "axs"]},)"
                             R"( {"on": "axs[0, 1]", "call": "twinx", "as": "tw"}]})";
    EXPECT_EQ(cp::axesNames(grid, std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf", &error),
              (std::vector<std::string>{"axs[0, 0]", "axs[0, 1]", "axs[1, 0]", "axs[1, 1]", "tw"}));
    EXPECT_EQ(error, "");
    EXPECT_EQ(cp::axesNames(kFigure, "", &error), (std::vector<std::string>{"ax"}));
    // an Axes the file does not name has no name
    EXPECT_EQ(cp::axesNames(R"({"version": 1, "calls": [{"call": "figure"}, {"call": "plot", "args": [[0, 1]]}]})", "", &error),
              (std::vector<std::string>{""}));
}

// A check that runs the calls without drawing: what they refuse, or "".
TEST(Edit, AFigureIsCheckedWithoutDrawing) {
    const std::string fonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    EXPECT_EQ(cp::checkFigure(kFigure, fonts), "");
    std::string error;
    const std::string bad = cp::setKeyword(kFigure, 1, "linewidth", R"("wide")", {"lw"}, &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(cp::checkFigure(bad, fonts), "ax.plot: linewidth must be a finite number");
    EXPECT_NE(cp::checkFigure("{", fonts), "");
}

// matplotlib's bundled styles, and the figure file's style (plt.style.use) set, changed or removed.
TEST(Edit, StylesAreNamedAndSet) {
    const auto names = cp::styleNames();
    ASSERT_EQ(names.size(), 31u);
    EXPECT_NE(std::find(names.begin(), names.end(), "ggplot"), names.end());
    EXPECT_NE(std::find(names.begin(), names.end(), "dark_background"), names.end());
    EXPECT_EQ(std::find(names.begin(), names.end(), "default"), names.end());  // (the defaults are no style)
    std::string error;
    const std::string bmh = cp::setStyle(kFigure, R"("bmh")", &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(bmh.rfind(R"({"version":1,"style":"bmh","calls":)", 0), 0u) << bmh;
    const std::string none = cp::setStyle(kFigure, "", &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(none.find("style"), std::string::npos) << none;
    const std::string added = cp::setStyle(none, R"(["classic", "fast"])", &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(added.rfind(R"({"version":1,"style":["classic","fast"],"calls":)", 0), 0u) << added;
    EXPECT_EQ(cp::setStyle(kFigure, R"("no such style")", &error), "");
    EXPECT_NE(error, "");
}

TEST(Edit, WithBlocksKeepTheirCalls) {
    const std::string figure = R"({"version":1,"calls":[{"call":"rc_context","args":[{"$dict":{"font.size":8}}],"calls":[{"call":"subplots","as":["fig","ax"]}]},)"
                               R"({"on":"ax","call":"set_title","args":["a"]},{"on":"plt.rcParams","call":"update","args":[{"$dict":{"font.size":9}}]}]})";
    std::string error;
    const std::string edited = cp::setArgument(figure, 1, 0, R"("b")", &error);
    ASSERT_EQ(error, "");
    EXPECT_NE(edited.find(R"("calls":[{"call":"subplots","as":["fig","ax"]}]})"), std::string::npos) << edited;
    EXPECT_NE(edited.find(R"("args":["b"])"), std::string::npos) << edited;
}
