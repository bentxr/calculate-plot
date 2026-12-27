// The library's public API (include/calculate-plot/calculate-plot.hpp) against the figure corpus: what an
// application gets from a figure file.
#include "calculate-plot/calculate-plot.hpp"
#include "png/png.hpp"
#include "support/json.hpp"
#include "support/sha256.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <cmath>
#include <map>
#include <sstream>

namespace fs = std::filesystem;
namespace cp = calculate_plot;

namespace {

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

const fs::path kFigures = fs::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/figures";
const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

calculate_plot::png::Image decoded(const std::string& file) {
    std::string error;
    const auto image = calculate_plot::png::decodePng(file, &error);
    EXPECT_TRUE(image.has_value()) << error;
    return image ? *image : calculate_plot::png::Image{};
}

const char* const kCases[] = {"corpus_legend_box", "mathtext_rules", "hatch_legend", "style_ggplot", "pyplot_subplot"};

}  // namespace

TEST(Api, APngIsTheReference) {
    for (const char* name : kCases) {
        std::string error;
        const auto png = cp::drawPng(readFile(kFigures / name / "fig.json"), kFonts, &error);
        ASSERT_EQ(error, "") << name;
        const auto mine = decoded(png), want = decoded(readFile(kFigures / name / "ref.png"));
        EXPECT_EQ(mine.width, want.width) << name;
        EXPECT_EQ(mine.height, want.height) << name;
        EXPECT_TRUE(mine.rgba == want.rgba) << name;
    }
}

TEST(Api, AnSvgAndAScriptAreTheReferences) {
    for (const char* name : kCases) {
        std::string error;
        EXPECT_EQ(cp::drawSvg(readFile(kFigures / name / "fig.json"), kFonts, &error), readFile(kFigures / name / "ref.svg")) << name;
        EXPECT_EQ(error, "") << name;
        EXPECT_EQ(cp::exportPython(readFile(kFigures / name / "fig.json"), &error), readFile(kFigures / name / "fig.py")) << name;
        EXPECT_EQ(error, "") << name;
    }
}

TEST(Api, APdfIsTheReference) {
    for (const char* name : {"pdf_text_basic", "pdf_mathtext", "pdf_colorbar"}) {
        std::string error;
        EXPECT_TRUE(cp::drawPdf(readFile(kFigures / name / "fig.json"), kFonts, &error) == readFile(kFigures / name / "ref.pdf")) << name;
        EXPECT_EQ(error, "") << name;
    }
    std::string error;
    EXPECT_EQ(cp::drawPdf("{", kFonts, &error), "");
    EXPECT_NE(error, "");
}

TEST(Api, PostScriptIsTheReferenceWithoutItsDate) {
    std::istringstream list(readFile(kFigures.parent_path() / "ps_hashes.txt"));
    std::string name, eps, ps;
    while (list >> name >> eps >> ps && name != "ps_landscape_a4") {}
    const std::string figureFile = readFile(kFigures / "ps_landscape_a4" / "fig.json");
    const auto dated = [](std::string file) {
        const std::string creator = "%%Creator: calculate-plot\n";
        const auto at = file.find(creator);
        EXPECT_NE(at, std::string::npos);
        return at == std::string::npos ? file : file.insert(at + creator.size(), "%%CreationDate: Thu Jan 01 00:00:00 1970\n");
    };
    std::string error = "x";
    EXPECT_EQ(calculate_plot::support::sha256Hex(dated(cp::drawEps(figureFile, kFonts, &error))), eps);
    EXPECT_EQ(error, "");
    EXPECT_EQ(calculate_plot::support::sha256Hex(dated(cp::drawPs(figureFile, kFonts, &error))), ps);
    EXPECT_EQ(error, "");
    EXPECT_EQ(cp::drawPs("{", kFonts, &error), "");
    EXPECT_NE(error, "");
}

TEST(Api, FontsMayComeAsBytes) {
    // the application holds the font files (as resources, say): drawing then needs no directory
    std::map<std::string, std::string> files;
    for (const auto& entry : fs::directory_iterator(kFonts)) files[entry.path().filename().string()] = readFile(entry.path());
    cp::useFontBytes([&files](std::string_view name) {
        const auto it = files.find(std::string(name));
        return it == files.end() ? std::string_view() : std::string_view(it->second);
    });
    for (const char* name : kCases) {
        std::string error;
        const auto png = cp::drawPng(readFile(kFigures / name / "fig.json"), "/no/such/directory", &error);
        EXPECT_EQ(error, "") << name;
        EXPECT_TRUE(decoded(png).rgba == decoded(readFile(kFigures / name / "ref.png")).rgba) << name;
        EXPECT_EQ(cp::drawSvg(readFile(kFigures / name / "fig.json"), "", &error), readFile(kFigures / name / "ref.svg")) << name;
    }
    cp::useFontBytes(nullptr);
}

TEST(Api, TheScreenDrawsAtTheDevicePixelRatio) {
    // as matplotlib's Qt canvas: the figure's dpi times the ratio, without the savefig settings
    const std::string figure = readFile(kFigures / "corpus_legend_box" / "fig.json");
    std::string error;
    const auto one = cp::drawScreen(figure, 1.0, kFonts, &error);
    ASSERT_EQ(error, "");
    const auto want = decoded(readFile(kFigures / "corpus_legend_box" / "ref.png"));
    EXPECT_EQ(one.width, want.width);
    EXPECT_EQ(one.height, want.height);
    EXPECT_TRUE(one.rgba == want.rgba);
    const auto two = cp::drawScreen(figure, 2.0, kFonts, &error);
    ASSERT_EQ(error, "");
    EXPECT_EQ(two.width, 2 * want.width);
    EXPECT_EQ(two.height, 2 * want.height);
    EXPECT_EQ(two.rgba.size(), std::size_t(two.width) * std::size_t(two.height) * 4);
}

// _set_device_pixel_ratio: set_dpi holds on a screen of one pixel per logical pixel; with more, the dpi the figure was
// made with is the one multiplied. A saved figure has that dpi too.
TEST(Api, SetDpiIsForScreensOfOnePixelPerLogicalPixel) {
    const std::string figure = R"({"version": 1, "calls": [{"call": "figure", "kwargs": {"figsize": {"$tuple": [4, 3]}}, "as": ["fig"]},
        {"on": "fig", "call": "set_dpi", "args": [50]}]})";
    std::string error;
    EXPECT_EQ(cp::drawScreen(figure, 1.0, kFonts, &error).width, 200) << error;
    EXPECT_EQ(cp::drawScreen(figure, 2.0, kFonts, &error).width, 800) << error;
}

// As matplotlib's Qt canvas on a widget of W x H logical pixels: the dpi times the ratio, then the figure resized to
// the widget (set_size_inches(W * ratio / dpi, H * ratio / dpi)), its layout engine run again at that size.
TEST(Api, TheCanvasDrawsTheFigureAtItsSize) {
    calculate_plot::support::JsonError jsonError;
    const auto oracle = calculate_plot::support::parseJson(readFile(fs::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/oracle/screen.json"), &jsonError);
    ASSERT_TRUE(oracle.has_value()) << jsonError.message;
    std::size_t checked = 0;
    for (const auto& c : oracle->find("cases")->items()) {
        const auto number = [&c](const char* key) { return c.find(key)->asNumber(); };
        const std::string name = c.find("case")->asString();
        const cp::Canvas canvas{number("width"), number("height"), number("ratio")};
        std::string error;
        const auto image = cp::drawCanvas(readFile(kFigures / name / "fig.json"), canvas, kFonts, &error);
        const std::string where = name + " " + std::to_string(canvas.width) + "x" + std::to_string(canvas.height) + "@" + std::to_string(canvas.devicePixelRatio);
        EXPECT_EQ(error, "") << where;
        EXPECT_EQ(image.width, int(number("buffer_width"))) << where;
        EXPECT_EQ(image.height, int(number("buffer_height"))) << where;
        const std::string bytes(image.rgba.begin(), image.rgba.end());
        EXPECT_EQ(calculate_plot::support::sha256Hex(bytes), c.find("buffer_sha256")->asString()) << where;
        ++checked;
    }
    EXPECT_EQ(checked, 60u);
}

TEST(Api, ACanvasOfNoSizeIsRefused) {
    const std::string figure = readFile(kFigures / "corpus_legend_box" / "fig.json");
    for (const cp::Canvas canvas : {cp::Canvas{0, 100, 1}, cp::Canvas{100, -1, 1}, cp::Canvas{100, 100, 0}, cp::Canvas{std::nan(""), 100, 1}}) {
        std::string error;
        EXPECT_EQ(cp::drawCanvas(figure, canvas, kFonts, &error).width, 0);
        EXPECT_NE(error, "");
    }
}

TEST(Api, WhatCannotBeDrawnSaysWhy) {
    std::string error;
    EXPECT_TRUE(cp::drawPng("{", kFonts, &error).empty());
    EXPECT_NE(error.find("not valid JSON"), std::string::npos) << error;
    EXPECT_TRUE(cp::drawPng(R"({"version": 1, "calls": [{"call": "bogus"}]})", kFonts, &error).empty());
    EXPECT_EQ(error, "unsupported call: plt.bogus");
    EXPECT_TRUE(cp::exportPython("[]", &error).empty());
    EXPECT_FALSE(error.empty());
    EXPECT_EQ(cp::drawScreen("{", 1.0, kFonts, &error).width, 0);
}

// savedSize against the PNGs that matplotlib wrote, whose size is in their first bytes
TEST(Api, SavedSizeIsThatOfTheFile) {
    std::size_t compared = 0;
    for (const auto& entry : fs::directory_iterator(kFigures)) {
        const std::string file = readFile(entry.path() / "fig.json"), png = readFile(entry.path() / "ref.png");
        if (png.size() < 24 || file.find("tight\"") != std::string::npos || file.find("bbox") != std::string::npos || file.find("$column") != std::string::npos) continue;
        const auto number = [&](std::size_t at) {
            double v = 0;
            for (std::size_t i = at; i < at + 4; ++i) v = v * 256 + double(static_cast<unsigned char>(png[i]));
            return v;
        };
        std::string error;
        const cp::PixelSize size = cp::savedSize(file, kFonts, &error);
        if (!error.empty()) continue;  // (it refers to tables)
        EXPECT_EQ(size.width, number(16)) << entry.path().filename();
        EXPECT_EQ(size.height, number(20)) << entry.path().filename();
        ++compared;
    }
    EXPECT_GT(compared, 600u);
    std::string error;
    EXPECT_EQ(cp::savedSize("{", kFonts, &error).width, 0);
    EXPECT_NE(error, "");
}

TEST(Api, FiguresTooLargeToDrawAreRefused) {
    const auto figure = [](const std::string& size, const std::string& dpi) {
        return R"({"version": 1, "calls": [{"call": "figure", "kwargs": {"figsize": [)" + size + R"(], "dpi": )" + dpi + "}}]}";
    };
    const auto why = [&](const std::string& size, const std::string& dpi) {
        std::string error;
        EXPECT_EQ(cp::drawPng(figure(size, dpi), kFonts, &error), "");
        return error;
    };
    // matplotlib's own limit and words
    EXPECT_EQ(why("83886.08, 0.01", "100"), "Image size of 8388608x1 pixels is too large. It must be less than 2^23 in each direction.");
    EXPECT_EQ(why("0.01, 83886.08", "100"), "Image size of 1x8388608 pixels is too large. It must be less than 2^23 in each direction.");
    // where matplotlib's memory ends
    const std::string most = sizeof(void*) > 4 ? "268435456" : "67108864";
    EXPECT_EQ(why("1000, 1000", "100"), "Image size of 100000x100000 pixels is too large to be drawn: at most " + most + " in all.");
    EXPECT_NE(why("0.0001, 0.0001", "1000000"), "");
    std::string error;
    EXPECT_EQ(cp::savedSize(figure("1000, 1000", "100"), kFonts, &error).width, 100000);
    EXPECT_EQ(error, "");
    EXPECT_NE(cp::drawPng(figure("83886.07, 0.01", "100"), kFonts, &error), "") << error;
    EXPECT_TRUE(cp::drawScreen(figure("1000, 1000", "100"), 1, kFonts, &error).rgba.empty());
    EXPECT_NE(error, "");
    // no pixels are needed for these
    EXPECT_NE(cp::drawSvg(figure("1000, 1000", "100"), kFonts, &error), "") << error;
    EXPECT_NE(cp::drawPdf(figure("100, 100", "1000"), kFonts, &error), "") << error;
}
