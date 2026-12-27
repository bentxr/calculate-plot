// The mouse on 3D axes (calculate_plot::navigate, pointerTexts) against matplotlib's own handlers on an emulated Qt canvas
// (tests/oracle/navigation3d.json, written by tools/oracle/make_navigation3d_oracle.py): after each drag, the same angles, limits
// and pixels.
#include "calculate-plot/calculate-plot.hpp"
#include "support/json.hpp"
#include "support/sha256.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;
namespace cp = calculate_plot;
using calculate_plot::support::Json;

namespace {

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

const fs::path kSource = fs::path(CALCULATE_PLOT_SOURCE_DIR);
const std::string kFonts = (kSource / "fonts/ttf").string();

Json oracle() {
    calculate_plot::support::JsonError error;
    return calculate_plot::support::parseJson(readFile(kSource / "tests/oracle/navigation3d.json"), &error).value_or(Json());
}

// The figure file of a case with one more parameter
std::string figureWith(const std::string& name, const std::string& style) {
    std::string file = readFile(kSource / "tests/figures" / name / "fig.json");
    const std::string layout = "\"constrained\"";  // (the oracle's figures have no layout engine)
    if (const std::size_t at = file.find(layout); at != std::string::npos) file.replace(at, layout.size(), "\"none\"");
    const std::string entry = "\"axes3d.mouserotationstyle\": \"" + style + "\"";
    const std::size_t rc = file.find("\"rc\"");
    if (rc == std::string::npos) return file.insert(file.find('{') + 1, "\"rc\": {" + entry + "}, ");
    const std::size_t open = file.find('{', rc);
    const bool empty = file.find_first_not_of(" \n\t", open + 1) == file.find('}', open);
    return file.insert(open + 1, entry + (empty ? "" : ", "));
}

std::pair<double, double> point(const Json& v) { return {v[0].asNumber(), v[1].asNumber()}; }

// Another library of sines gives other last digits (in the browser, not glibc's): angles this near are then the same
#ifdef __EMSCRIPTEN__
constexpr double kNear = 1e-10;
#else
constexpr double kNear = 0;
#endif

}  // namespace

class Navigation3DGestures : public testing::TestWithParam<std::size_t> {};
constexpr std::size_t kGestureParts = 8;

TEST_P(Navigation3DGestures, TurnMoveAndZoomAsMatplotlib) {
    const Json file = oracle();
    ASSERT_NE(file.find("cases"), nullptr);
    const std::size_t stride = std::getenv("CALCULATE_PLOT_FULL") ? 1 : 7;  // (15 gestures on each Axes)
    const auto& all = file.find("cases")->items();
    ASSERT_GT(all.size(), 1000u);
    std::vector<std::size_t> chosen;
    for (std::size_t i = 0; i < all.size(); ++i) {  // (those that turn a rolled view by its angles are few: all of them)
        const Json* view = all[i].find("view");
        const bool rolled = view && !view->isNull() && all[i].find("style")->asString() == "azel" && std::strtod((*view)[2].asString().c_str(), nullptr) != 0;
        if (i % stride == 0 || rolled) chosen.push_back(i);
    }
    for (std::size_t turn = GetParam(); turn < chosen.size(); turn += kGestureParts) {
        const std::size_t i = chosen[turn];
        const Json& c = all[i];
        const auto number = [&c](const char* key) { return c.find(key)->asNumber(); };
        const std::string figure = figureWith(c.find("case")->asString(), c.find("style")->asString());
        const cp::Canvas canvas{number("width"), number("height"), number("ratio")};
        cp::Gesture g;
        const std::string tool = c.find("tool")->asString();
        g.tool = tool == "pan" ? cp::Gesture::Tool::Pan : tool == "zoom" ? cp::Gesture::Tool::Zoom : cp::Gesture::Tool::Free;
        g.button = int(number("button"));
        g.key = c.find("key")->isNull() ? std::string() : c.find("key")->asString();
        std::tie(g.fromX, g.fromY) = point(*c.find("from"));
        std::tie(g.toX, g.toY) = point(*c.find("to"));
        for (const Json& p : c.find("between")->items()) g.between.push_back(point(p));
        const std::string where = std::to_string(i) + ": " + c.find("case")->asString() + " axes " + std::to_string(int(number("axes"))) + " " + tool + " button " +
                                  std::to_string(g.button) + " " + c.find("style")->asString() + " key '" + g.key + "'";
        std::string error;
        const std::string after = cp::navigate(figure, canvas, g, kFonts, &error);
        ASSERT_EQ(error, "") << where;
        if (c.find("ignored")) {
            EXPECT_EQ(after, figure) << where;
            continue;
        }
        const auto image = cp::drawCanvas(after, canvas, kFonts, &error);
        ASSERT_EQ(error, "") << where;
        double level = 1;  // how far the axes are from being seen edge-on, where a last digit says which panes are behind
        std::string views;
        level = std::abs(std::remainder(std::strtod((*c.find("view"))[0].asString().c_str(), nullptr), 90));
        for (const Json& v : c.find("view")->items()) views += std::to_string(std::strtod(v.asString().c_str(), nullptr)) + " ";
        if (kNear == 0 || level > kNear) {
            EXPECT_EQ(calculate_plot::support::sha256Hex(std::string(image.rgba.begin(), image.rgba.end())), c.find("sha256")->asString())
                << where << "\nours: ..." << after.substr(after.size() > 400 ? after.size() - 400 : 0) << "\nmatplotlib's: " << views;
        }
        // the angles to the last digit, as the file keeps them
        if (tool == "free" && g.button == 1) {
            const auto parsed = calculate_plot::support::parseJson(after, nullptr);
            const Json& last = parsed->find("calls")->items().back();
            ASSERT_EQ(last.find("call")->asString(), "view_init") << where;
            const char* const names[] = {"elev", "azim", "roll"};
            for (std::size_t k = 0; k < 3; ++k)
                EXPECT_NEAR(last.find("kwargs")->find(names[k])->asNumber(), std::strtod((*c.find("view"))[k].asString().c_str(), nullptr), kNear) << where;
        }
    }
}

INSTANTIATE_TEST_SUITE_P(Mouse, Navigation3DGestures, testing::Range(std::size_t(0), kGestureParts));

TEST(Navigation3D, ThePointersTextIsThePlaceOnTheNearestPane) {
    const Json file = oracle();
    ASSERT_NE(file.find("texts"), nullptr);
    std::size_t count = 0;
    for (const Json& c : file.find("texts")->items()) {
        std::vector<std::pair<double, double>> at;
        for (const Json& p : c.find("at")->items()) at.push_back(point(p));
        std::string error;
        const auto texts = cp::pointerTexts(figureWith(c.find("case")->asString(), "arcball"),
                                            {c.find("width")->asNumber(), c.find("height")->asNumber(), c.find("ratio")->asNumber()}, at, kFonts, &error);
        ASSERT_EQ(error, "");
        ASSERT_EQ(texts.size(), at.size());
        for (std::size_t i = 0; i < at.size(); ++i, ++count) EXPECT_EQ(texts[i], c.find("at")->items()[i][2].asString()) << c.find("case")->asString() << " " << i;
    }
    EXPECT_GT(count, 200u);
}

TEST(Navigation3D, ADragWithoutAToolDoesNothingOnOtherAxes) {
    const std::string figure = readFile(kSource / "tests/figures/corpus_legend_box/fig.json");
    std::string error;
    cp::Gesture g;
    g.tool = cp::Gesture::Tool::Free;
    g.fromX = 300, g.fromY = 200, g.toX = 320, g.toY = 220;
    EXPECT_EQ(cp::navigate(figure, cp::Canvas{640, 480, 1}, g, kFonts, &error), figure);
    EXPECT_EQ(error, "");
}
