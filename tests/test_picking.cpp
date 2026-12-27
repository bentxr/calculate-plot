// What is under the pointer: which artists contain a point, as matplotlib tells it (tests/oracle/picking.json, written by
// tools/oracle/make_picking_oracle.py), and which layer and row of a table that is.
#include "calculate-plot/calculate-plot.hpp"
#include "calculate-plot/tables.hpp"
#include "engine/engine.hpp"
#include "model/figure_model.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace fs = std::filesystem;
namespace engine = calculate_plot::engine;
namespace model = calculate_plot::model;
namespace cp = calculate_plot;
using calculate_plot::support::Json;

namespace {

const fs::path kSource = CALCULATE_PLOT_SOURCE_DIR;

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

engine::DrawOptions options() {
    engine::DrawOptions o;
    o.fontDirectory = (kSource / "fonts/ttf").string();
    return o;
}

std::string written(const std::vector<engine::Contained>& hits) {
    std::string out;
    for (const auto& h : hits) {
        out += std::to_string(h.axes) + "." + std::to_string(h.child) + ":";
        for (const int i : h.indices) out += std::to_string(i) + ",";
        out += " ";
    }
    return out;
}

}  // namespace

TEST(Picking, ArtistsContainWhatMatplotlibsDo) {
    calculate_plot::support::JsonError jsonError;
    const auto oracle = calculate_plot::support::parseJson(readFile(kSource / "tests/oracle/picking.json"), &jsonError);
    ASSERT_TRUE(oracle.has_value()) << jsonError.message;
    std::size_t hits = 0;
    for (const Json& c : oracle->find("cases")->items()) {
        const std::string name = c.find("case")->asString();
        std::string error;
        const auto figure = model::parseFigure(readFile(kSource / "tests/figures" / name / "fig.json"), &error);
        ASSERT_TRUE(figure) << name << ": " << error;
        std::vector<std::array<double, 2>> points;
        for (const Json& p : c.find("points")->items()) points.push_back({p[0].asNumber(), p[1].asNumber()});
        const auto got = engine::contained(*figure, c.find("ratio")->asNumber(), {c.find("width")->asNumber(), c.find("height")->asNumber()}, points, options());
        ASSERT_EQ(got.error, "") << name;
        ASSERT_EQ(got.points.size(), points.size()) << name;
        for (std::size_t i = 0; i < points.size(); ++i) {
            std::vector<engine::Contained> expected;
            for (const Json& h : (*c.find("hits"))[i].items()) {
                engine::Contained e{std::size_t(h[0].asNumber()), std::size_t(h[1].asNumber()), {}};
                for (const Json& at : h[2].items()) e.indices.push_back(int(at.asNumber()));
                expected.push_back(std::move(e));
            }
            hits += expected.size();
            EXPECT_EQ(written(got.points[i]), written(expected)) << name << " at " << points[i][0] << ", " << points[i][1];
        }
    }
    EXPECT_GT(hits, 1000u);
}

namespace {

const std::string kFonts = (kSource / "fonts/ttf").string();
const std::vector<double> kX{1, 3, 5, 7, 9}, kY{2, 8, 4, 6, 1};

cp::Column reals(const std::vector<double>& values) {
    cp::Column c(cp::ColumnType::Real);
    for (const double v : values) c.appendReal(v);
    return c;
}

// x, y and gap (y without its third) of five rows, and "late", the rows with x > 4
std::vector<cp::Table> tables() {
    cp::Table t;
    t.name = "t";
    std::string why;
    cp::ExpressionError wrong;
    EXPECT_TRUE(t.addColumn("x", reals(kX), &why)) << why;
    EXPECT_TRUE(t.addColumn("y", reals(kY), &why)) << why;
    EXPECT_TRUE(t.addColumn("gap", reals({2, 8, std::nan(""), 6, 1}), &why)) << why;
    EXPECT_TRUE(t.addSubset("late", "x > 4", &wrong)) << wrong.message;
    return {t};
}

// An Axes from 0 to 10 both ways that fills a canvas of 500 x 500, with these calls after it
std::string figureOf(const std::string& calls) {
    return R"({"version": 1, "calls": [{"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_axes", "args": [[0, 0, 1, 1]], "as": "ax"}, )" + calls +
           R"(, {"on": "ax", "call": "set_xlim", "args": [0, 10]}, {"on": "ax", "call": "set_ylim", "args": [0, 10]}]})";
}

// "call:table:row" of what is at a point of the Axes, "" for nothing
std::string at(const std::string& figure, double x, double y, const std::vector<cp::Table>& of = tables()) {
    std::string error;
    const auto got = cp::pick(figure, cp::Canvas{500, 500, 1}, x * 50, 500 - y * 50, kFonts, &error, &of);
    EXPECT_EQ(error, "");
    if (!got) return "";
    return std::to_string(got->call) + ":" + got->table + ":" + (got->row ? std::to_string(*got->row) : "-");
}

std::string column(const std::string& name, const std::string& subset = "") {
    return R"({"$column": {"table": "t", "column": ")" + name + "\"" + (subset.empty() ? "" : R"(, "subset": ")" + subset + "\"") + "}}";
}

std::string call(const std::string& method, const std::string& args, const std::string& kwargs = "{}") {
    return R"({"on": "ax", "call": ")" + method + R"(", "args": [)" + args + R"(], "kwargs": )" + kwargs + "}";
}

}  // namespace

namespace {

std::vector<cp::LayerRows> rowsOn(const std::string& figure, const std::vector<cp::Table>& of = tables(), double ratio = 1) {
    std::string error;
    auto out = cp::layerRows(figure, cp::Canvas{500, 500, ratio}, kFonts, &error, of);
    EXPECT_EQ(error, "");
    return out;
}

}  // namespace

TEST(Picking, EachMarkIsItsRow) {
    for (const std::string method : {"scatter", "plot", "bar", "stem", "step", "errorbar"}) {
        const std::string figure = figureOf(call(method, column("x") + ", " + column("y")));
        for (std::size_t row = 0; row < kX.size(); ++row)
            EXPECT_EQ(at(figure, kX[row], kY[row] - 0.02), "2:t:" + std::to_string(row)) << method;
        EXPECT_EQ(at(figure, 9.8, 9.8), "") << method;
    }
    const std::string across = figureOf(call("barh", column("x") + ", " + column("y")));
    for (std::size_t row = 0; row < kX.size(); ++row) EXPECT_EQ(at(across, 0.5, kX[row]), "2:t:" + std::to_string(row));
}

TEST(Picking, OfASubsetTheRowIsTheTables) {
    for (const std::string method : {"scatter", "plot", "bar"}) {
        const std::string figure = figureOf(call(method, column("x", "late") + ", " + column("y", "late")));
        EXPECT_EQ(at(figure, 1, 1.98), "") << method;
        for (std::size_t row = 2; row < kX.size(); ++row) EXPECT_EQ(at(figure, kX[row], kY[row] - 0.02), "2:t:" + std::to_string(row)) << method;
    }
}

TEST(Picking, MissingValuesDoNotShiftTheRows) {
    for (const std::string method : {"scatter", "plot", "bar"}) {
        const std::string figure = figureOf(call(method, column("x") + ", " + column("gap")));
        for (const std::size_t row : {0u, 1u, 3u, 4u}) EXPECT_EQ(at(figure, kX[row], kY[row] - 0.02), "2:t:" + std::to_string(row)) << method;
    }
}

TEST(Picking, ALineIsItsNearestPoint) {
    const std::string figure = figureOf(call("plot", column("x") + ", " + column("y")));
    EXPECT_EQ(at(figure, 1.6, 3.8), "2:t:0");
    EXPECT_EQ(at(figure, 2.4, 6.2), "2:t:1");
}

TEST(Picking, InsideALargeMarkerToo) {
    const std::string figure = figureOf(call("scatter", column("x") + ", " + column("y"), R"({"s": 4000})"));
    EXPECT_EQ(at(figure, 3, 8), "2:t:1");
    EXPECT_EQ(at(figure, 3.3, 7.8), "2:t:1");
}

// Where two marks lie over the point, the one whose middle is nearer, whichever way they lie
TEST(Picking, OfTwoMarksTheNearer) {
    cp::Table t;
    t.name = "t";
    std::string why;
    EXPECT_TRUE(t.addColumn("x", reals({5, 5}), &why));
    EXPECT_TRUE(t.addColumn("y", reals({4, 6}), &why));
    const std::string figure = figureOf(call("scatter", column("x") + ", " + column("y"), R"({"s": 40000})"));
    EXPECT_EQ(at(figure, 5, 4.4, {t}), "2:t:0");
    EXPECT_EQ(at(figure, 5, 5.6, {t}), "2:t:1");
    const std::string across = figureOf(call("scatter", column("y") + ", " + column("x"), R"({"s": 40000})"));
    EXPECT_EQ(at(across, 4.4, 5, {t}), "2:t:0");
    EXPECT_EQ(at(across, 5.6, 5, {t}), "2:t:1");
}

TEST(Picking, TheTopmostLayerIsPicked) {
    const std::string dots = call("scatter", column("x") + ", " + column("y"), R"({"zorder": 5})"), bars = call("bar", column("x") + ", " + column("y"));
    EXPECT_EQ(at(figureOf(dots + ", " + bars), 3, 8), "2:t:1");     // by zorder
    EXPECT_EQ(at(figureOf(dots + ", " + bars), 3, 4), "3:t:1");     // under it, the bar
    const std::string line = call("plot", column("x") + ", " + column("y"));
    EXPECT_EQ(at(figureOf(line + ", " + line), 3, 8), "3:t:1");     // of the same zorder, the last
}

// On 3D axes each mark is its row too, though they are drawn from the farthest; and a box has six faces
TEST(Picking, OfThe3DAxesToo) {
    cp::Table t = cp::readText("x,y,z\n1,5,2\n4,1,9\n2,2,5\n5,4,1\n3,3,7\n", cp::TextFormat(), nullptr);
    t.name = "t";
    const std::vector<cp::Table> tables{t};
    const auto c = [](const char* name) { return R"({"$column": {"table": "t", "column": ")" + std::string(name) + "\"}}"; };
    const std::string three = c("x") + ", " + c("y") + ", " + c("z");
    for (const std::string& call : {R"("scatter", "args": [)" + three + "]", R"("scatter", "args": [)" + three + R"(], "kwargs": {"s": 90, "c": )" + c("z") + "}", R"("plot", "args": [)" + three + R"(, "o"])",
                                    R"("bar3d", "args": [)" + three + R"(, 0.5, 0.5, 0.5])", R"("stem", "args": [)" + three + "]"}) {
        const std::string file = R"({"version": 1, "calls": [{"call": "subplots", "kwargs": {"subplot_kw": {"$dict": {"projection": "3d"}}}, "as": ["fig", "ax"]}, {"on": "ax", "call": )" + call + "}]}";
        std::string error;
        const auto drawn = cp::DrawnFigure::open(file, {640, 480, 2}, options().fontDirectory, &error, &tables);
        ASSERT_TRUE(drawn) << error;
        const auto layers = drawn->layerRows(&error);
        ASSERT_EQ(layers.size(), 1u) << call << error;
        ASSERT_EQ(layers[0].rows, (std::vector<std::size_t>{0, 1, 2, 3, 4})) << call;
        for (std::size_t i = 0; i < 5; ++i) {
            ASSERT_TRUE(std::isfinite(layers[0].x[i])) << call;
            const auto picked = drawn->pick(layers[0].x[i], layers[0].y[i], &error);
            ASSERT_TRUE(picked && picked->row) << call << i;
            EXPECT_EQ(*picked->row, i) << call;
        }
        // the highest one is the second row, and the lowest the fourth: from the front they are seen so
        EXPECT_LT(layers[0].y[1], layers[0].y[3]) << call;
    }
}

TEST(Picking, AHiddenCallCountsButIsNotPicked) {
    std::string hidden = call("scatter", column("x") + ", " + column("y"));
    hidden.insert(1, R"("hidden": true, )");
    EXPECT_EQ(at(figureOf(hidden + ", " + call("bar", column("x") + ", " + column("y"))), 3, 7.98), "3:t:1");
}

TEST(Picking, ACellIsTheRowThatFillsIt) {
    cp::Table t;
    t.name = "t";
    std::string why;
    // two rows of three cells, not in their order, and the last row of the table in the cell of the first
    EXPECT_TRUE(t.addColumn("x", reals({1, 2, 3, 3, 2, 1, 1}), &why));
    EXPECT_TRUE(t.addColumn("y", reals({1, 1, 1, 2, 2, 2, 1}), &why));
    EXPECT_TRUE(t.addColumn("z", reals({1, 2, 3, 4, 5, 6, 7}), &why));
    const auto grid = [](const std::string& rest) { return R"({"$grid": {"table": "t", "x": "x", "y": "y", )" + rest + "}}"; };
    const std::string z = grid(R"("z": "z")");
    const std::string mesh = figureOf(call("pcolormesh", grid(R"("axis": "x")") + ", " + grid(R"("axis": "y")") + ", " + z));
    EXPECT_EQ(at(mesh, 1.2, 1.2, {t}), "2:t:6");
    EXPECT_EQ(at(mesh, 3, 1, {t}), "2:t:2");
    EXPECT_EQ(at(mesh, 3, 2, {t}), "2:t:3");
    EXPECT_EQ(at(mesh, 1, 2, {t}), "2:t:5");
    EXPECT_EQ(at(mesh, 8, 8, {t}), "");
    const auto cells = rowsOn(mesh, {t});
    ASSERT_EQ(cells.size(), 1u);
    ASSERT_EQ(cells[0].rows.size(), 7u);  // (two of them in one cell)
    EXPECT_NEAR(cells[0].x[6], 50, 1e-6);
    EXPECT_NEAR(cells[0].y[6], 450, 1e-6);
    EXPECT_NEAR(cells[0].x[3], 150, 1e-6);
    EXPECT_NEAR(cells[0].y[3], 400, 1e-6);
    for (const std::string origin : {"upper", "lower"}) {  // the columns are at 0, 1 and 2, the rows at 0 and 1
        const std::string image = figureOf(call("imshow", z, R"({"origin": ")" + origin + R"(", "aspect": "auto"})"));
        EXPECT_EQ(at(image, 0.1, 0.1, {t}), "2:t:6") << origin;
        EXPECT_EQ(at(image, 2, 0.1, {t}), "2:t:2") << origin;
        EXPECT_EQ(at(image, 0.1, 1, {t}), "2:t:5") << origin;
        EXPECT_EQ(at(image, 2, 1.2, {t}), "2:t:3") << origin;
        const auto pixels = rowsOn(image, {t});
        ASSERT_EQ(pixels.size(), 1u);
        EXPECT_NEAR(pixels[0].x[2], 100, 1e-6) << origin;
        EXPECT_NEAR(pixels[0].y[2], 500, 1e-6) << origin;
        EXPECT_NEAR(pixels[0].y[3], 450, 1e-6) << origin;
    }
}

TEST(Picking, WhatHasNoRowSaysItsLayer) {
    EXPECT_EQ(at(figureOf(call("hist", column("y"), R"({"bins": 5, "range": [0, 10]})")), 1, 0.5), "2:t:-");
    EXPECT_EQ(at(figureOf(call("plot", "[1, 3], [2, 8]")), 1, 2), "2::-");
    EXPECT_EQ(at(figureOf(call("fill_between", column("x") + ", " + column("y"))), 3, 1), "2:t:-");
    const std::string block = R"({"call": "rc_context", "args": [{"$dict": {"lines.linewidth": 3}}], "calls": [{"on": "ax", "call": "scatter", "args": [[1], [1]]}, )" +
                              call("scatter", column("x") + ", " + column("y")) + "]}";
    EXPECT_EQ(at(figureOf(block), 3, 8), "2::-");
}

TEST(Picking, AWrongCanvasSaysWhy) {
    std::string error;
    const std::string figure = figureOf(call("plot", "[1, 3], [2, 8]"));
    EXPECT_FALSE(cp::pick(figure, cp::Canvas{0, 500, 1}, 1, 1, kFonts, &error));
    EXPECT_EQ(error, "the canvas size must be positive and finite");
    EXPECT_FALSE(cp::pick(figure, cp::Canvas{500, 500, 1}, std::nan(""), 1, kFonts, &error));
    EXPECT_EQ(error, "the point must be finite");
    EXPECT_FALSE(cp::pick("{", cp::Canvas{500, 500, 1}, 1, 1, kFonts, &error));
    EXPECT_NE(error, "");
}

TEST(Picking, ARegionHoldsWhatMatplotlibsDoes) {
    calculate_plot::support::JsonError jsonError;
    const auto oracle = calculate_plot::support::parseJson(readFile(kSource / "tests/oracle/picking.json"), &jsonError);
    ASSERT_TRUE(oracle.has_value()) << jsonError.message;
    std::size_t inside = 0;
    for (const Json& r : oracle->find("regions")->items()) {
        std::vector<std::pair<double, double>> corners;
        for (const Json& c : r.find("corners")->items()) corners.emplace_back(c[0].asNumber(), c[1].asNumber());
        std::vector<double> x, y;
        for (const Json& p : r.find("points")->items()) x.push_back(p[0].asNumber()), y.push_back(p[1].asNumber());
        const auto got = cp::inRegion(corners, x, y);
        ASSERT_EQ(got.size(), x.size());
        for (std::size_t i = 0; i < x.size(); ++i) {
            EXPECT_EQ(int(got[i]), int((*r.find("inside"))[i].asNumber())) << x[i] << ", " << y[i] << " in one of " << corners.size() << " corners";
            inside += got[i];
        }
    }
    EXPECT_GT(inside, 300u);
    EXPECT_EQ(cp::inRegion({{0, 0}, {2, 0}, {2, 2}, {0, 2}}, {1, std::nan(""), 1}, {1, 1, INFINITY}), (std::vector<bool>{true, false, false}));
    EXPECT_EQ(cp::inRegion({{0, 0}, {2, 0}}, {1}, {0}), std::vector<bool>{false});
}

TEST(Picking, EachRowIsWhereItIsDrawn) {
    for (const double ratio : {1.0, 2.0})
        for (const std::string method : {"scatter", "plot", "bar", "stem", "step", "errorbar", "barh"}) {
            const auto layers = rowsOn(figureOf(call(method, column("x") + ", " + column("y"))), tables(), ratio);
            ASSERT_EQ(layers.size(), 1u) << method;
            EXPECT_EQ(layers[0].call, 2u);
            EXPECT_EQ(layers[0].axes, "ax");
            EXPECT_EQ(layers[0].table, "t");
            ASSERT_EQ(layers[0].rows, (std::vector<std::size_t>{0, 1, 2, 3, 4})) << method;
            for (std::size_t i = 0; i < kX.size(); ++i) {
                EXPECT_NEAR(layers[0].x[i], (method == "barh" ? kY[i] : kX[i]) * 50, 1e-6) << method;
                EXPECT_NEAR(layers[0].y[i], 500 - (method == "barh" ? kX[i] : kY[i]) * 50, 1e-6) << method;
            }
        }
}

TEST(Picking, RowsOfSubsetsAndMissingValuesAndTheView) {
    const auto late = rowsOn(figureOf(call("scatter", column("x", "late") + ", " + column("y", "late"))));
    ASSERT_EQ(late.size(), 1u);
    EXPECT_EQ(late[0].rows, (std::vector<std::size_t>{2, 3, 4}));
    EXPECT_NEAR(late[0].x[0], 250, 1e-6);
    const auto gap = rowsOn(figureOf(call("plot", column("x") + ", " + column("gap"))));
    ASSERT_EQ(gap.size(), 1u);
    EXPECT_TRUE(std::isnan(gap[0].y[2]));
    EXPECT_NEAR(gap[0].y[3], 200, 1e-6);
    const auto view = rowsOn(figureOf(call("scatter", column("x") + ", " + column("y")) + R"(, {"on": "ax", "call": "set_position", "args": [[0, 0, 0.5, 1]]})"));
    ASSERT_EQ(view.size(), 1u);
    EXPECT_NEAR(view[0].x[4], 225, 1e-6);  // (all in the narrower Axes)
    std::string narrow = figureOf(call("scatter", column("x") + ", " + column("y")));
    narrow.replace(narrow.find("[0, 10]"), 7, "[2, 10]");
    const auto cut = rowsOn(narrow);
    ASSERT_EQ(cut.size(), 1u);
    EXPECT_TRUE(std::isnan(cut[0].x[0]));  // (x = 1 is outside)
    EXPECT_FALSE(std::isnan(cut[0].x[1]));
}

TEST(Picking, SeveralLinesAreALayerEachAndOthersNone) {
    const auto two = rowsOn(figureOf(call("plot", column("x") + ", " + column("y") + ", " + column("x") + ", " + column("x"))));
    ASSERT_EQ(two.size(), 2u);
    EXPECT_NEAR(two[1].y[4], 50, 1e-6);
    EXPECT_TRUE(rowsOn(figureOf(call("hist", column("y")))).empty());
    EXPECT_TRUE(rowsOn(figureOf(call("plot", "[1, 2], [3, 4]"))).empty());
    std::string error;
    cp::layerRows("{", cp::Canvas{500, 500, 1}, kFonts, &error, tables());
    EXPECT_NE(error, "");
    cp::layerRows(figureOf(call("plot", column("x"))), cp::Canvas{0, 500, 1}, kFonts, &error, tables());
    EXPECT_EQ(error, "the canvas size must be positive and finite");
}

TEST(Picking, TheRowsInARegion) {
    const auto layers = rowsOn(figureOf(call("scatter", column("x") + ", " + column("y")) + ", " + call("bar", column("x", "late") + ", " + column("y", "late"))));
    ASSERT_EQ(layers.size(), 2u);
    const auto in = cp::regionRows(layers, {{100, 0}, {400, 0}, {400, 350}, {100, 350}});  // x from 2 to 8, y above 3
    ASSERT_EQ(in.size(), 2u);
    EXPECT_EQ(in[0].rows, (std::vector<std::size_t>{1, 2, 3}));
    EXPECT_EQ(in[1].rows, (std::vector<std::size_t>{2, 3}));
    EXPECT_EQ(in[1].call, 3u);
    EXPECT_EQ(in[0].x.size(), 3u);
}

TEST(Picking, PointsOfTheCanvasInTheDataOfALayersAxes) {
    const auto all = tables();
    std::string error;
    const auto of = [&](const std::string& figure, std::size_t call, double ratio = 1) {
        auto got = cp::dataPoints(figure, cp::Canvas{500, 500, ratio}, call, {{0, 500}, {250, 100}}, kFonts, &error, &all);
        EXPECT_EQ(error, "");
        return got;
    };
    const std::string dots = call("scatter", column("x") + ", " + column("y"));
    for (const double ratio : {1.0, 2.0}) {
        const auto linear = of(figureOf(dots), 2, ratio);
        ASSERT_TRUE(linear);
        EXPECT_FALSE(linear->polar);
        EXPECT_NEAR(linear->at[0].first, 0, 1e-12);
        EXPECT_NEAR(linear->at[1].first, 5, 1e-12);
        EXPECT_NEAR(linear->at[1].second, 8, 1e-12);
    }
    const std::string log = R"({"version": 1, "calls": [{"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_axes", "args": [[0, 0, 1, 1]], "as": "ax"}, )" + dots +
                            R"(, {"on": "ax", "call": "set_xscale", "args": ["log"]}, {"on": "ax", "call": "set_xlim", "args": [1, 100]}, {"on": "ax", "call": "set_ylim", "args": [10, 0]}]})";
    const auto scaled = of(log, 2);
    ASSERT_TRUE(scaled);
    EXPECT_NEAR(scaled->at[0].first, 1, 1e-12);
    EXPECT_NEAR(scaled->at[1].first, 10, 1e-11);
    EXPECT_NEAR(scaled->at[1].second, 2, 1e-12);  // (upside down)
    const std::string polar = R"({"version": 1, "calls": [{"call": "figure", "as": "fig"}, {"on": "fig", "call": "add_axes", "args": [[0, 0, 1, 1]], "kwargs": {"projection": "polar"}, "as": "ax"}, )" + dots + "]}";
    ASSERT_TRUE(of(polar, 2));
    EXPECT_TRUE(of(polar, 2)->polar);
    EXPECT_FALSE(of(figureOf(dots), 1));  // it draws nothing
    EXPECT_FALSE(cp::dataPoints(figureOf(dots), cp::Canvas{0, 500, 1}, 2, {}, kFonts, &error, &all));
    EXPECT_EQ(error, "the canvas size must be positive and finite");
}

// A figure drawn once answers every question as the functions that draw it for each, in any order and again
TEST(Picking, AKeptFigureAnswersAsOneDrawnForEachQuestion) {
    const std::vector<cp::Table> of = tables();
    const std::string shared = R"({"version": 1, "calls": [{"call": "subplots", "args": [2, 2], "kwargs": {"sharex": true, "layout": "constrained"}, "as": ["fig", "axs"]},)"
                               R"( {"on": "axs[0, 0]", "call": "scatter", "args": [)" + column("x") + ", " + column("y") + R"(]}, {"on": "axs[1, 0]", "call": "bar", "args": [)" + column("x") + ", " + column("y") +
                               R"(]}, {"on": "axs[0, 1]", "call": "set_yscale", "args": ["log"]}, {"on": "axs[0, 1]", "call": "plot", "args": [)" + column("x") + ", " + column("y") +
                               R"(]}, {"on": "axs[1, 1]", "call": "set_aspect", "args": ["equal"]}, {"on": "axs[1, 1]", "call": "plot", "args": [[1, 2, 4]]}]})";
    const cp::Canvas canvas{500, 400, 1.5};
    std::string error;
    const auto kept = cp::DrawnFigure::open(shared, canvas, kFonts, &error, &of);
    ASSERT_TRUE(kept) << error;
    const auto same = [&](const cp::Image& a, const cp::Image& b) { return a.width == b.width && a.height == b.height && a.rgba == b.rgba && a.width > 0; };
    for (int again = 0; again < 2; ++again) {
        for (const auto tool : {cp::Gesture::Tool::Pan, cp::Gesture::Tool::Zoom})
            for (const double x : {120., 380.})
                for (const double y : {100., 300.})
                    for (const int button : {1, 3}) {
                        cp::Gesture g;
                        g.tool = tool, g.button = button, g.fromX = x, g.fromY = y, g.toX = x + 40, g.toY = y - 25;
                        const std::string after = kept->navigate(g, &error);
                        EXPECT_EQ(error, "");
                        EXPECT_NE(after, shared);
                        EXPECT_EQ(after, cp::navigate(shared, canvas, g, kFonts, &error, &of));
                        EXPECT_EQ(kept->pointerTexts({{x, y}}, &error), cp::pointerTexts(shared, canvas, {{x, y}}, kFonts, &error, &of));
                        const auto one = kept->pick(x, y, &error), other = cp::pick(shared, canvas, x, y, kFonts, &error, &of);
                        ASSERT_EQ(one.has_value(), other.has_value());
                        if (one) {
                            EXPECT_TRUE(one->call == other->call && one->table == other->table && one->row == other->row);
                        }
                    }
        const auto rows = kept->layerRows(&error), fresh = cp::layerRows(shared, canvas, kFonts, &error, of);
        ASSERT_EQ(rows.size(), 3u);
        ASSERT_EQ(fresh.size(), 3u);
        for (std::size_t i = 0; i < 3; ++i) EXPECT_TRUE(rows[i].rows == fresh[i].rows && rows[i].x == fresh[i].x && rows[i].y == fresh[i].y && rows[i].axes == fresh[i].axes);
        const std::vector<std::pair<double, double>> points(1, std::make_pair(100.5, 300.5));
        const auto in = kept->dataPoints(4, points, &error), freshIn = cp::dataPoints(shared, canvas, 4, points, kFonts, &error, &of);
        ASSERT_TRUE(in && freshIn);
        ASSERT_EQ(in->at.size(), 1u);
        EXPECT_EQ(in->at, freshIn->at);
        EXPECT_TRUE(same(kept->image(&error), cp::drawCanvas(shared, canvas, kFonts, &error, &of)));
    }
}

TEST(Picking, AFigureThatCannotBeDrawnIsNotKept) {
    std::string error;
    EXPECT_FALSE(cp::DrawnFigure::open("{", cp::Canvas{500, 500, 1}, kFonts, &error));
    EXPECT_NE(error, "");
    EXPECT_FALSE(cp::DrawnFigure::open(figureOf(call("plot", column("x"))), cp::Canvas{500, 500, 1}, kFonts, &error));  // without its tables
    EXPECT_NE(error, "");
    EXPECT_FALSE(cp::DrawnFigure::open(figureOf(call("plot", "[1, 2]")), cp::Canvas{500, 0, 1}, kFonts, &error));
    EXPECT_EQ(error, "the canvas size must be positive and finite");
    EXPECT_FALSE(cp::DrawnFigure::open(figureOf(call("set_title", R"("$\\frac{1$")")), cp::Canvas{500, 500, 1}, kFonts, &error));  // raised while drawing
    EXPECT_NE(error, "");
}
