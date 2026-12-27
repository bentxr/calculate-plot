// Editing a figure file through the public API (the app's editor changes the document only this way): the calls
// it holds, a keyword or an argument set or removed, a call appended or removed. Everything not edited keeps its
// exact text (a float 3.0 stays a float, 1e-05 stays as written).
#include "calculate-plot/calculate-plot.hpp"

#include <gtest/gtest.h>

#include <algorithm>

namespace cp = calculate_plot;

namespace {

const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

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

// Which calls are on 3D axes, that take other data: by the name that the axes were given last
TEST(Edit, TheCallsOn3DAxes) {
    std::string error;
    const auto solid = [&](const std::string& calls) {
        std::string out;
        for (const cp::FigureCall& c : cp::figureCalls(R"({"version": 1, "calls": [)" + calls + "]}", &error)) out += c.solid ? '3' : '2';
        EXPECT_EQ(error, "") << calls;
        return out;
    };
    const std::string on = R"(, {"on": ")", plot = R"(", "call": "plot", "args": [[1, 2]]})", panels = R"({"call": "subplots", "args": [1, 2], "kwargs": {"subplot_kw": )";
    EXPECT_EQ(solid(R"({"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_subplot", "kwargs": {"projection": "3d"}, "as": "ax"}, {"on": "fig", "call": "add_subplot", "as": "bx"})" +
                    on + "ax" + plot + on + "bx" + plot + on + "ax.zaxis" + plot), "222323");
    EXPECT_EQ(solid(panels + R"({"$dict": {"projection": "3d"}}}, "as": ["fig", "axs"]})" + on + "axs[1]" + plot + on + "fig" + R"(", "call": "suptitle", "args": ["a"]})"), "232");
    EXPECT_EQ(solid(panels + R"({"$dict": {"projection": "polar"}}}, "as": ["fig", "axs"]})" + on + "axs[0]" + plot), "22");
    EXPECT_EQ(solid(R"({"call": "axes", "kwargs": {"projection": "3d"}, "as": "ax"})" + on + "ax" + plot + R"(, {"call": "axes", "as": "ax"})" + on + "ax" + plot), "2322");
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
    // one past the last, of every call that takes a number
    const std::size_t past = cp::figureCalls(kFigure, &error).size();
    const std::string none = "the figure file has no call " + std::to_string(past);
    EXPECT_EQ(cp::setKeyword(kFigure, past, "color", "1", {}, &error), "");
    EXPECT_EQ(error, none);
    EXPECT_EQ(cp::setArgument(kFigure, past, 0, "1", &(error = "")), "");
    EXPECT_EQ(error, none);
    EXPECT_EQ(cp::setArguments(kFigure, past, {"1"}, &(error = "")), "");
    EXPECT_EQ(error, none);
    EXPECT_EQ(cp::removeCall(kFigure, past, &(error = "")), "");
    EXPECT_EQ(error, none);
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

// Figures that refer to tables: which, by another name, and without one
namespace {
const char* const kTables =
    R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )"
    R"({"on": "ax", "call": "scatter", "args": [{"$column": {"table": "stars", "column": "ra"}}, {"$expr": {"table": "stars", "expression": "dec * 2", "subset": "bright"}}], )"
    R"("kwargs": {"label": "stars", "c": {"$column": {"table": "gaia", "column": "bv"}}}}, )"
    R"({"on": "ax", "call": "hist", "args": [[{"$column": {"table": "gaia", "column": "mag"}}]]}, {"on": "ax", "call": "set_title", "args": ["stars"]}]})";
}  // namespace

TEST(EditTables, NamesTheTablesOfAFigure) {
    std::string error;
    EXPECT_EQ(cp::figureTables(kTables, &error), (std::vector<std::string>{"stars", "gaia"}));
    EXPECT_EQ(cp::figureTables(kFigure, &error), std::vector<std::string>());
    EXPECT_EQ(error, "");
    EXPECT_EQ(cp::figureTables("{", &error), std::vector<std::string>());
    EXPECT_NE(error, "");
}

TEST(EditTables, RenamesATableAndNothingElse) {
    std::string error;
    const std::string renamed = cp::renameTable(kTables, "stars", "my \"stars\"", &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(cp::figureTables(renamed, &error), (std::vector<std::string>{"my \"stars\"", "gaia"}));
    const auto calls = cp::figureCalls(renamed, &error);
    ASSERT_EQ(calls.size(), 4u);
    EXPECT_EQ(calls[1].arguments[1], R"({"$expr":{"table":"my \"stars\"","expression":"dec * 2","subset":"bright"}})");
    EXPECT_EQ(calls[1].keywords[0].second, "\"stars\"");  // a label that reads the same
    EXPECT_EQ(calls[3].arguments[0], "\"stars\"");
    EXPECT_EQ(cp::renameTable(renamed, "my \"stars\"", "stars", &error), cp::renameTable(kTables, "none", "other", &error));
    EXPECT_NE(cp::renameTable(kTables, "stars", "gaia", &error), "");  // (whether the name is free is the caller's to know)
    EXPECT_EQ(cp::renameTable("{", "a", "b", &error), "");
    EXPECT_NE(error, "");
}

TEST(EditTables, RemovesTheCallsThatUseATable) {
    std::string error;
    const std::string without = cp::removeTable(kTables, "gaia", &error);  // both use it, one of them only for its colours
    ASSERT_EQ(error, "");
    const auto calls = cp::figureCalls(without, &error);
    ASSERT_EQ(calls.size(), 2u);
    EXPECT_EQ(calls[1].method, "set_title");
    EXPECT_EQ(cp::figureCalls(cp::removeTable(kTables, "stars", &error), &error).size(), 3u);
    EXPECT_EQ(cp::figureCalls(cp::removeTable(kTables, "none", &error), &error).size(), 4u);
    // and with them what is made of what they drew, however far; a block of calls keeps its others
    const char* const named = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )"
                              R"({"on": "ax", "call": "scatter", "args": [{"$column": {"table": "t", "column": "a"}}, [1]], "as": ["s"]}, {"on": "fig", "call": "colorbar", "args": [{"$ref": "s"}]}]})";
    EXPECT_EQ(cp::figureCalls(cp::removeTable(named, "t", &error), &error).size(), 1u);
    EXPECT_EQ(error, "");
    const char* const chain = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )"
                              R"({"on": "ax", "call": "scatter", "args": [{"$column": {"table": "t", "column": "a"}}, [1]], "as": "s"}, )"
                              R"({"on": "fig", "call": "colorbar", "args": [{"$ref": "s"}], "as": "cb"}, {"on": "cb.ax", "call": "set_title", "args": ["b"]}, )"
                              R"({"on": "ax", "call": "set_title", "args": ["s"]}]})";
    const auto left = cp::figureCalls(cp::removeTable(chain, "t", &error), &error);
    EXPECT_EQ(error, "");
    ASSERT_EQ(left.size(), 2u);
    EXPECT_EQ(left[1].on, "ax");
}

// Columns of a table that a figure refers to: which, by another name, and without one
namespace {
const char* const kColumns =
    R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )"
    R"({"on": "ax", "call": "scatter", "args": [{"$column": {"table": "stars", "column": "ra"}}, {"$expr": {"table": "stars", "expression": "dec * ra", "subset": "dec > 0"}}], )"
    R"("kwargs": {"label": "dec"}}, )"
    R"({"on": "ax", "call": "hist", "args": [{"$column": {"table": "gaia", "column": "dec"}}]}, )"
    R"({"on": "ax", "call": "hist", "args": [{"$column": {"table": "stars", "column": "ra", "subset": "bright"}}]}]})";

cp::Table skyTable() {
    cp::Table t;
    t.name = "stars";
    std::string error;
    cp::ExpressionError why;
    for (const char* name : {"ra", "dec", "mag"}) {
        cp::Column c(cp::ColumnType::Real);
        c.appendReal(1);
        EXPECT_TRUE(t.addColumn(name, c, &error));
    }
    EXPECT_TRUE(t.addSubset("bright", "mag < 3", &why));
    return t;
}
}  // namespace

TEST(EditColumns, NamesTheColumnsOfATable) {
    std::string error;
    EXPECT_EQ(cp::figureColumns(kColumns, skyTable(), &error), (std::vector<std::string>{"ra", "dec"}));
    EXPECT_EQ(error, "");
    EXPECT_EQ(cp::figureColumns("{", skyTable(), &error), std::vector<std::string>());
    EXPECT_NE(error, "");
}

TEST(EditColumns, RenamesAColumnOfOneTable) {
    std::string error;
    const auto calls = cp::figureCalls(cp::renameColumn(kColumns, skyTable(), "dec", "my dec", &error), &error);
    ASSERT_EQ(error, "");
    ASSERT_EQ(calls.size(), 4u);
    EXPECT_EQ(calls[1].arguments[0], R"({"$column":{"table":"stars","column":"ra"}})");
    EXPECT_EQ(calls[1].arguments[1], R"({"$expr":{"table":"stars","expression":"col(\"my dec\") * ra","subset":"col(\"my dec\") > 0"}})");
    EXPECT_EQ(calls[1].keywords[0].second, "\"dec\"");  // a label that reads the same
    EXPECT_EQ(calls[2].arguments[0], R"({"$column":{"table":"gaia","column":"dec"}})");
    const auto others = cp::figureCalls(cp::renameColumn(kColumns, skyTable(), "ra", "dec2", &error), &error);
    EXPECT_EQ(others[3].arguments[0], R"({"$column":{"table":"stars","column":"dec2","subset":"bright"}})");
    EXPECT_EQ(cp::renameColumn("{", skyTable(), "ra", "x", &error), "");
    EXPECT_NE(error, "");
}

TEST(EditColumns, RemovesTheCallsThatUseAColumn) {
    std::string error;
    const auto calls = cp::figureCalls(cp::removeColumn(kColumns, skyTable(), "dec", &error), &error);
    ASSERT_EQ(error, "");
    ASSERT_EQ(calls.size(), 3u);
    EXPECT_EQ(calls[1].arguments[0], R"({"$column":{"table":"gaia","column":"dec"}})");
    EXPECT_EQ(cp::figureCalls(cp::removeColumn(kColumns, skyTable(), "ra", &error), &error).size(), 2u);
    EXPECT_EQ(cp::figureCalls(cp::removeColumn(kColumns, skyTable(), "mag", &error), &error).size(), 4u);
}

TEST(EditSubsets, FollowTheirNamesAndGo) {
    std::string error;
    EXPECT_EQ(cp::figureSubsets(kColumns, skyTable(), &error), std::vector<std::string>{"bright"});
    const auto calls = cp::figureCalls(cp::renameSubset(kColumns, skyTable(), "bright", "lit", &error), &error);
    ASSERT_EQ(error, "");
    ASSERT_EQ(calls.size(), 4u);
    EXPECT_EQ(calls[3].arguments[0], R"({"$column":{"table":"stars","column":"ra","subset":"lit"}})");
    EXPECT_EQ(cp::figureCalls(cp::removeSubset(kColumns, skyTable(), "bright", &error), &error).size(), 3u);
    EXPECT_EQ(cp::figureCalls(cp::removeSubset(kColumns, skyTable(), "none", &error), &error).size(), 4u);
    // within a condition, an expression and a grid; not of another table, nor a text that reads the same
    const std::string file = R"figure({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]},
        {"on": "ax", "call": "plot", "args": [{"$expr": {"table": "stars", "expression": "np.where(bright, ra, 0)", "subset": "~bright & (ra > 1)"}}], "kwargs": {"label": "bright"}},
        {"on": "ax", "call": "plot", "args": [{"$column": {"table": "gaia", "column": "ra", "subset": "bright"}}]},
        {"on": "ax", "call": "pcolormesh", "args": [{"$grid": {"table": "stars", "x": "ra", "y": "dec", "z": "mag", "subset": "bright"}}]}]})figure";
    const auto renamed = cp::figureCalls(cp::renameSubset(file, skyTable(), "bright", "lit", &error), &error);
    ASSERT_EQ(renamed.size(), 4u) << error;
    EXPECT_EQ(renamed[1].arguments[0], R"json({"$expr":{"table":"stars","expression":"np.where(lit, ra, 0)","subset":"~lit & (ra > 1)"}})json");
    EXPECT_EQ(renamed[1].keywords[0].second, "\"bright\"");
    EXPECT_EQ(renamed[2].arguments[0], R"({"$column":{"table":"gaia","column":"ra","subset":"bright"}})");
    EXPECT_NE(renamed[3].arguments[0].find(R"("subset":"lit")"), std::string::npos);
    EXPECT_EQ(cp::renameSubset("{", skyTable(), "bright", "x", &error), "");
    EXPECT_NE(error, "");
}

TEST(Edit, SetsAllTheArguments) {
    std::string error;
    const std::string figure = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "plot", "args": [[0, 1.0], [2, 3], "ro"], "as": "l"}]})";
    const std::string one = cp::setArguments(figure, 1, {"[2.50, 1e-3]", "\"b\""}, &error);
    EXPECT_EQ(error, "");
    EXPECT_NE(one.find(R"("call":"plot","args":[[2.50,1e-3],"b"],"as":"l")"), std::string::npos) << one;
    EXPECT_EQ(cp::figureCalls(cp::setArguments(figure, 1, {}, &error), &error)[1].arguments.size(), 0u);
    EXPECT_EQ(cp::setArguments(figure, 2, {}, &error), "");
    EXPECT_NE(error, "");
    EXPECT_EQ(cp::setArguments(figure, 1, {"[1,"}, &error), "");
    EXPECT_NE(error, "");
}

// Layers: calls that are hidden, removed with what is made of them, moved and duplicated
namespace {

using namespace calculate_plot;
const std::string kLayers = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]},
    {"on": "ax", "call": "scatter", "args": [[0, 1, 2], [1, 0, 2]], "kwargs": {"c": [1, 2, 3]}, "as": "dots"},
    {"on": "fig", "call": "colorbar", "args": [{"$ref": "dots"}], "as": "bar"},
    {"on": "bar", "call": "set_label", "args": ["n"]},
    {"on": "ax", "call": "plot", "args": [[0, 1], [0, 1]]},
    {"on": "ax", "call": "bar", "args": [[0, 1], [0, 1]]}]})";

std::vector<std::string> methods(const std::string& figure) {
    std::string error;
    std::vector<std::string> out;
    for (const FigureCall& c : figureCalls(figure, &error)) out.push_back((c.hidden ? "(" : "") + c.method + (c.hidden ? ")" : ""));
    EXPECT_EQ(error, "");
    return out;
}
using Methods = std::vector<std::string>;

}  // namespace

TEST(EditLayers, AHiddenCallIsKeptButNotMadeNorWhatUsesIt) {
    std::string error;
    const std::string hidden = setHidden(kLayers, 1, true, &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(methods(hidden), (Methods{"subplots", "(scatter)", "colorbar", "set_label", "plot", "bar"}));
    const std::string without = removeLayer(kLayers, 1, &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(methods(without), (Methods{"subplots", "plot", "bar"}));
    EXPECT_EQ(exportPython(hidden, &error), exportPython(without, &error));
    EXPECT_EQ(drawPng(hidden, kFonts, &error), drawPng(without, kFonts, &error));
    EXPECT_EQ(error, "");
    // shown again, the file is as it was
    EXPECT_EQ(setHidden(hidden, 1, false, &error), setHidden(kLayers, 1, false, &error));
    EXPECT_EQ(methods(setHidden(hidden, 1, false, &error)), methods(kLayers));
    // an edit of another call leaves it hidden
    EXPECT_EQ(methods(setKeyword(hidden, 4, "color", "\"k\"", {}, &error))[1], "(scatter)");
    EXPECT_EQ(setHidden(kLayers, 6, true, &error), "");
    EXPECT_NE(error, "");
    EXPECT_NE(checkFigure(R"({"version": 1, "calls": [{"call": "figure", "hidden": 1}]})", kFonts), "");
}

TEST(EditLayers, ANameGivenAgainIsNotHidden) {
    std::string error;
    const std::string figure = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]},
        {"on": "ax", "call": "scatter", "args": [[0, 1], [1, 0]], "as": "s", "hidden": true},
        {"on": "ax", "call": "scatter", "args": [[0, 1], [1, 0]], "as": "s"},
        {"on": "s", "call": "set_alpha", "args": [0.5]}]})";
    EXPECT_NE(exportPython(figure, &error).find("set_alpha"), std::string::npos);
}

TEST(EditLayers, AreMovedWithWhatUsesThem) {
    std::string error;
    EXPECT_EQ(methods(moveCall(kLayers, 1, 4, &error)), (Methods{"subplots", "plot", "scatter", "colorbar", "set_label", "bar"}));
    EXPECT_EQ(methods(moveCall(kLayers, 1, 5, &error)), (Methods{"subplots", "plot", "bar", "scatter", "colorbar", "set_label"}));
    EXPECT_EQ(methods(moveCall(kLayers, 4, 1, &error)), (Methods{"subplots", "plot", "scatter", "colorbar", "set_label", "bar"}));
    EXPECT_EQ(methods(moveCall(kLayers, 5, 4, &error)), (Methods{"subplots", "scatter", "colorbar", "set_label", "bar", "plot"}));
    EXPECT_EQ(methods(moveCall(kLayers, 4, 4, &error)), methods(kLayers));
    EXPECT_EQ(error, "");
    EXPECT_EQ(moveCall(kLayers, 4, 0, &error), "");  // before its Axes is made
    EXPECT_NE(error, "");
    EXPECT_EQ(moveCall(kLayers, 1, 9, &error), "");
    EXPECT_NE(error, "");
}

TEST(EditLayers, AreMadeTwice) {
    std::string error;
    const std::string twice = duplicateCall(kLayers, 1, &error);
    EXPECT_EQ(error, "");
    const auto calls = figureCalls(twice, &error);
    ASSERT_EQ(calls.size(), 7u);
    EXPECT_EQ(calls[2].method, "scatter");
    EXPECT_EQ(calls[2].arguments, calls[1].arguments);
    EXPECT_EQ(calls[2].keywords, calls[1].keywords);
    EXPECT_TRUE(calls[2].as.empty());
    EXPECT_EQ(calls[1].as, (std::vector<std::string>{"dots"}));
}

// The columns of a grid are its table's, as those of other references are
TEST(EditTables, GridsNameTheirColumns) {
    cp::Table cells = cp::readText("a,b,v\n1,1,2\n2,1,3\n1,2,4\n2,2,5\n", cp::TextFormat(), nullptr);
    cells.name = "cells";
    const std::string file = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "pcolormesh", "args": [)"
                             R"({"$grid": {"table": "cells", "x": "a", "y": "b", "axis": "x"}}, {"$grid": {"table": "cells", "x": "a", "y": "b", "axis": "y"}}, )"
                             R"({"$grid": {"table": "cells", "x": "a", "y": "b", "z": "v", "subset": "v > 1"}}]}]})";
    std::string error;
    EXPECT_EQ(cp::figureTables(file, &error), std::vector<std::string>{"cells"});
    EXPECT_EQ(cp::figureColumns(file, cells, &error), (std::vector<std::string>{"a", "b", "v"}));
    const std::string renamed = cp::renameColumn(file, cells, "v", "x", &error);
    EXPECT_NE(renamed.find(R"("z":"x","subset":"x > 1")"), std::string::npos) << renamed;
    EXPECT_NE(cp::renameColumn(file, cells, "a", "y", &error).find(R"("x":"y","y":"b","axis":"x")"), std::string::npos);
    EXPECT_NE(cp::renameTable(file, "cells", "z", &error).find(R"("table":"z","x":"a")"), std::string::npos);
    EXPECT_EQ(cp::figureCalls(cp::removeColumn(file, cells, "b", &error), &error).size(), 1u);
    EXPECT_EQ(cp::figureCalls(cp::removeTable(file, "cells", &error), &error).size(), 1u);
}

namespace {

// The calls of a figure, "on.method" with what they are named and the references of their arguments
std::string outline(const std::string& figure) {
    std::string error, out;
    for (const cp::FigureCall& c : cp::figureCalls(figure, &error)) {
        out += (out.empty() ? "" : " ") + (c.on.empty() ? "" : c.on + ".") + c.method;
        for (const std::string& n : c.as) out += "=" + n;
    }
    return error.empty() ? out : error;
}

std::string panels(const std::string& subplots, const std::string& calls, int rows, int columns) {
    std::string error;
    const std::string out = cp::setPanels(R"({"version": 1, "calls": [{"call": "subplots", )" + subplots + "}" + calls + "]}", rows, columns, &error);
    return error.empty() ? out : "refused: " + error;
}

}  // namespace

TEST(EditPanels, OneAxesBecomesAGridAndBack) {
    const std::string calls = R"(, {"on": "ax", "call": "imshow", "args": [[[1, 2], [3, 4]]], "as": "im"}, {"on": "ax.xaxis", "call": "set_tick_params"},)"
                              R"( {"on": "fig", "call": "colorbar", "args": [{"$ref": "im"}], "kwargs": {"ax": {"$ref": "ax"}}})";
    const std::string four = panels(R"("as": ["fig", "ax"], "kwargs": {"figsize": [4, 3]})", calls, 2, 2);
    EXPECT_EQ(outline(four), "subplots=fig=axs axs[0, 0].imshow=im axs[0, 0].xaxis.set_tick_params fig.colorbar");
    EXPECT_NE(four.find(R"("args":[2,2],"kwargs":{"figsize":[4,3]})"), std::string::npos) << four;
    EXPECT_NE(four.find(R"({"$ref":"axs[0, 0]"})"), std::string::npos) << four;
    EXPECT_EQ(cp::checkFigure(four, std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf"), "");
    std::string error;
    const std::string row = cp::setPanels(four, 1, 3, &error);
    EXPECT_EQ(outline(row), "subplots=fig=axs axs[0].imshow=im axs[0].xaxis.set_tick_params fig.colorbar");
    EXPECT_EQ(outline(cp::setPanels(row, 1, 1, &error)), "subplots=fig=ax ax.imshow=im ax.xaxis.set_tick_params fig.colorbar");
    EXPECT_EQ(cp::figureCalls(cp::setPanels(row, 1, 1, &error), &error)[0].arguments.size(), 0u);
}

// A panel keeps its place; one with calls does not go
TEST(EditPanels, APanelKeepsItsPlace) {
    const std::string calls = R"(, {"on": "axs[1, 0]", "call": "plot", "args": [[1, 2]]})";
    EXPECT_EQ(outline(panels(R"("args": [2, 2], "as": ["fig", "axs"])", calls, 3, 1)), "subplots=fig=axs axs[1].plot");
    EXPECT_EQ(outline(panels(R"("kwargs": {"nrows": 2, "ncols": 2}, "as": ["fig", "axs"])", calls, 2, 3)), "subplots=fig=axs axs[1, 0].plot");
    EXPECT_EQ(panels(R"("args": [2, 2], "as": ["fig", "axs"])", calls, 1, 2), "refused: the panel of row 2 and column 1 has something in it");
    const std::string second = R"(, {"on": "axs[1]", "call": "plot", "args": [[1, 2]]})";
    EXPECT_EQ(outline(panels(R"("args": [1, 2], "as": ["fig", "axs"])", second, 1, 3)), "subplots=fig=axs axs[1].plot");
    EXPECT_EQ(outline(panels(R"("args": [2, 1], "as": ["fig", "axs"])", second, 2, 2)), "subplots=fig=axs axs[1, 0].plot");
    // the sizes of rows and columns that are no more
    EXPECT_EQ(panels(R"("args": [2, 1], "kwargs": {"height_ratios": [1, 2], "sharex": true}, "as": ["fig", "axs"])", "", 3, 1).find("height_ratios"), std::string::npos);
    EXPECT_NE(panels(R"("args": [2, 1], "kwargs": {"height_ratios": [1, 2]}, "as": ["fig", "axs"])", "", 2, 2).find("height_ratios"), std::string::npos);
}

TEST(EditPanels, OnlyOfSubplots) {
    EXPECT_EQ(panels(R"("as": ["fig", "ax"])", "", 0, 1), "refused: a figure has a row and a column of panels at least");
    EXPECT_EQ(outline(panels(R"("args": [2, 2], "as": ["fig", "axs"])", R"(, {"on": "fig", "call": "add_subplot", "as": "ax"}, {"on": "ax", "call": "plot", "args": [[1]]})", 1, 1)), "subplots=fig=axs fig.add_subplot=ax ax.plot");  // (the name is taken)
    std::string error;
    EXPECT_EQ(cp::setPanels(R"({"version": 1, "calls": [{"call": "figure", "as": "fig"}]})", 1, 2, &error), "");
    EXPECT_EQ(error, "the panels of this figure were not made by subplots");
}

TEST(EditNames, ACallIsNamedAndWhatUsesPartOfItGoesWithIt) {
    const std::string file = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "hist2d", "args": [[1, 2], [1, 2]]}]})";
    std::string error;
    std::string named = cp::setName(file, 1, "counts", &error);
    EXPECT_EQ(outline(named), "subplots=fig=ax ax.hist2d=counts");
    named = cp::appendCall(named, R"({"on": "fig", "call": "colorbar", "args": [{"$ref": "counts[3]"}]})", &error);
    EXPECT_EQ(error, "");
    EXPECT_EQ(outline(cp::removeLayer(named, 1, &error)), "subplots=fig=ax");
    EXPECT_EQ(cp::checkFigure(cp::setHidden(named, 1, true, &error), std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf"), "");
    EXPECT_EQ(cp::setName(file, 1, "ax", &error), "");
    EXPECT_EQ(error, "the figure already has something named ax");
}

TEST(Colormaps, TheirNamesAndColours) {
    const auto names = cp::colormapNames();
    EXPECT_NE(std::find(names.begin(), names.end(), "viridis"), names.end());
    EXPECT_NE(std::find(names.begin(), names.end(), "viridis_r"), names.end());
    EXPECT_EQ(cp::colormapColours("gray", 3), (std::vector<std::uint32_t>{0xff000000, 0xff808080, 0xffffffff}));
    EXPECT_EQ(cp::colormapColours("no such one", 3), std::vector<std::uint32_t>());
}

TEST(EditSettings, AFigureSetsMatplotlibsSettings) {
    const auto all = cp::rcDefaults();
    const auto of = [&](const std::string& key) {
        for (const auto& [k, v] : all)
            if (k == key) return v;
        return std::string("none");
    };
    EXPECT_GT(all.size(), 150u);
    EXPECT_EQ(of("lines.linewidth"), "1.5");
    EXPECT_EQ(of("axes.facecolor"), "\"white\"");
    EXPECT_EQ(of("backend"), "none");  // (which draws nothing)
    const std::string file = R"({"version": 1, "style": "ggplot", "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})";
    std::string error;
    const std::string wide = cp::setRc(file, "lines.linewidth", "3", &error);
    EXPECT_EQ(wide, R"({"version":1,"style":"ggplot","rc":{"lines.linewidth":3},"calls":[{"call":"subplots","as":["fig","ax"]}]})") << error;
    const std::string both = cp::setRc(cp::setRc(wide, "axes.facecolor", "\"0.9\"", &error), "lines.linewidth", "2.0", &error);
    EXPECT_EQ(cp::figureRc(both, &error), (std::vector<std::pair<std::string, std::string>>{{"lines.linewidth", "2.0"}, {"axes.facecolor", "\"0.9\""}}));
    EXPECT_EQ(cp::setRc(wide, "lines.linewidth", "", &error).find("\"rc\""), std::string::npos);
    EXPECT_EQ(cp::setRc(file, "lines.linewidth", "\"wide\"", &error), "");
    EXPECT_NE(error, "");
    EXPECT_EQ(cp::setRc(file, "lines.nothing", "1", &error), "");
    EXPECT_NE(error, "");
}

// Every default can be set to itself
TEST(EditSettings, EveryDefaultIsTaken) {
    const std::string file = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})";
    for (const auto& [key, value] : cp::rcDefaults()) {
        std::string error;
        cp::setRc(file, key, value, &error);
        EXPECT_EQ(error, "") << key << " " << value;
    }
}

TEST(EditNames, ShapesAreMadeByMatplotlibsModules) {
    std::string error;
    std::string figure = R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})";
    figure = cp::appendCall(figure, R"({"on": "mpatches", "call": "Circle", "args": [[0.5, 0.5], 0.2], "as": "circle"})", &error);
    figure = cp::appendCall(figure, R"({"on": "ax", "call": "add_patch", "args": [{"$ref": "circle"}]})", &error);
    EXPECT_EQ(error, "");
    EXPECT_EQ(outline(figure), "subplots=fig=ax mpatches.Circle=circle ax.add_patch");
    EXPECT_EQ(outline(cp::removeLayer(figure, 1, &error)), "subplots=fig=ax");
}
