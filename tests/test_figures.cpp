// Figures drawn by calculate-plot's engine from their figure files: the draw calls equal the ones
// matplotlib made for the same figure (tests/figures/<case>/trace.json, recorded by
// tools/oracle/make_figures.py), field by field with doubles exact, and the pixels equal ref.png.
#include "engine/engine.hpp"
#include "model/figure_model.hpp"
#include "png/png.hpp"
#include "rc/rc_params.hpp"
#include "render/replay.hpp"
#include "render/pdf_replay.hpp"
#include "render/ps_replay.hpp"
#include "render/svg_replay.hpp"
#include "support/json.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include "support/sha256.hpp"

#include <algorithm>
#include <array>
#include <map>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

namespace fs = std::filesystem;
using calculate_plot::support::Json;
using calculate_plot::testing_support::firstDifference;

namespace {

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

fs::path figures() { return fs::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/figures"; }

std::vector<std::string> cases() {
    std::vector<std::string> names;
    for (const auto& entry : fs::directory_iterator(figures()))
        if (fs::exists(entry.path() / "trace.json")) names.push_back(entry.path().filename().string());
    std::sort(names.begin(), names.end());
    return names;
}

std::string pixelDifference(const calculate_plot::png::Image& got, const calculate_plot::png::Image& want) {
    if (got.width != want.width || got.height != want.height)
        return "size " + std::to_string(got.width) + "x" + std::to_string(got.height) + " instead of " +
               std::to_string(want.width) + "x" + std::to_string(want.height);
    long differing = 0;
    for (std::size_t i = 0; i < got.rgba.size(); i += 4)
        if (!std::equal(got.rgba.begin() + i, got.rgba.begin() + i + 4, want.rgba.begin() + i)) ++differing;
    return differing ? std::to_string(differing) + " pixels differ" : std::string();
}

calculate_plot::engine::DrawOptions drawOptions() {
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    return options;
}

std::string drawnTrace(const std::string& name) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(readFile(figures() / name / "fig.json"), &error);
    EXPECT_TRUE(figure.has_value()) << error;
    if (!figure) return {};
    const auto drawing = calculate_plot::engine::drawAgg(*figure, drawOptions());
    EXPECT_TRUE(drawing.error.empty()) << drawing.error;
    return drawing.trace;
}

// A case whose figure the engine cannot draw yet carries a PENDING file saying why (its references
// already serve the renderers' tests); the figure tests skip it.
class Figures : public testing::TestWithParam<std::string> {
protected:
    void SetUp() override {
        const fs::path pending = figures() / GetParam() / "PENDING";
        if (fs::exists(pending)) GTEST_SKIP() << readFile(pending);
    }
};

// A case whose pixels depend on the last bits of the C library's atan2, sin or cos (glibc's are the references;
// musl's differ on some inputs, see the decision on libms) carries a LIBM file of what may differ with another C
// library: "pixels-off-glibc: N", how many pixels; "numbers-off-glibc: X", by how much (relative) the numbers of the
// draw calls, whose SVG and PDF files are then not compared there. With glibc all is equal.
double allowedOffGlibc(const std::string& name, const std::string& key) {
    if (calculate_plot::testing_support::kReferenceLibm) return 0;
    std::istringstream lines(readFile(figures() / name / "LIBM"));
    for (std::string line; std::getline(lines, line);)
        if (line.rfind(key + ": ", 0) == 0) return std::strtod(line.c_str() + key.size() + 2, nullptr);
    return 0;
}
double numbersTolerance(const std::string& name) { return std::max(1e-12, allowedOffGlibc(name, "numbers-off-glibc")); }

TEST_P(Figures, DrawCallsEqualMatplotlibs) {
    const std::string mine = drawnTrace(GetParam());
    const auto got = calculate_plot::support::parseJson(mine, nullptr);
    ASSERT_TRUE(got.has_value()) << mine;
    const auto want = calculate_plot::support::parseJson(readFile(figures() / GetParam() / "trace.json"), nullptr);
    ASSERT_TRUE(want.has_value());
    EXPECT_EQ(firstDifference(*got, *want, "trace", {}, numbersTolerance(GetParam())), "");
}

TEST_P(Figures, PixelsEqualMatplotlibs) {
    calculate_plot::render::ReplayOptions options;
    options.text = calculate_plot::render::TextMode::Glyphs;
    options.fontDirectory = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    const auto result = calculate_plot::render::replayTrace(drawnTrace(GetParam()), options);
    ASSERT_TRUE(result.error.empty()) << result.error;
    std::string error;
    const auto want = calculate_plot::png::decodePng(readFile(figures() / GetParam() / "ref.png"), &error);
    ASSERT_TRUE(want.has_value()) << error;
    const std::string difference = pixelDifference(result.image, *want);
    if (const long allowed = long(allowedOffGlibc(GetParam(), "pixels-off-glibc")); allowed && !difference.empty() && difference.find(" pixels differ") != std::string::npos) {
        EXPECT_LE(std::strtol(difference.c_str(), nullptr, 10), allowed) << difference;
        return;
    }
    EXPECT_EQ(difference, "");
}

std::string drawnSvgTrace(const std::string& name) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(readFile(figures() / name / "fig.json"), &error);
    EXPECT_TRUE(figure.has_value()) << error;
    if (!figure) return {};
    const auto drawing = calculate_plot::engine::drawSvg(*figure, drawOptions());
    EXPECT_TRUE(drawing.error.empty()) << drawing.error;
    return drawing.trace;
}

// The SVG renderer's calls; "ids" (what matplotlib hashed into element ids) is the SVG renderer's
// own output, compared through the SVG bytes.
TEST_P(Figures, SvgDrawCallsEqualMatplotlibs) {
    const std::string mine = drawnSvgTrace(GetParam());
    const auto got = calculate_plot::support::parseJson(mine, nullptr);
    ASSERT_TRUE(got.has_value()) << mine;
    const auto want = calculate_plot::support::parseJson(readFile(figures() / GetParam() / "svg-trace.json"), nullptr);
    ASSERT_TRUE(want.has_value());
    EXPECT_EQ(firstDifference(*got, *want, "svg-trace", {"ids"}, numbersTolerance(GetParam())), "");
}

TEST_P(Figures, SvgBytesEqualMatplotlibs) {
    if (allowedOffGlibc(GetParam(), "numbers-off-glibc") > 0) GTEST_SKIP() << "another C library";
    const auto result = calculate_plot::render::replaySvgTrace(drawnSvgTrace(GetParam()),
                                                               std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf");
    ASSERT_TRUE(result.error.empty()) << result.error;
    EXPECT_TRUE(result.svg == readFile(figures() / GetParam() / "ref.svg")) << result.svg;
}

// The PDF, EPS and PostScript files of every case have the SHA-256 of matplotlib's (tests/pdf_hashes.txt and ps_hashes.txt, by
// tools/oracle/make_figures.py).
TEST_P(Figures, PagesHashAsMatplotlibs) {
    if (allowedOffGlibc(GetParam(), "numbers-off-glibc") > 0) GTEST_SKIP() << "another C library";
    static const std::map<std::string, std::string> hashes = [] {
        std::map<std::string, std::string> out;
        std::istringstream list(readFile(figures().parent_path() / "pdf_hashes.txt"));
        for (std::string name, hash; list >> name >> hash;) out[name] = hash;
        return out;
    }();
    const auto want = hashes.find(GetParam());
    ASSERT_NE(want, hashes.end()) << "no recorded hash";
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(readFile(figures() / GetParam() / "fig.json"), &error);
    ASSERT_TRUE(figure.has_value()) << error;
    const auto drawing = calculate_plot::engine::drawPdf(*figure, drawOptions());
    ASSERT_EQ(drawing.error, "");
    const auto result = calculate_plot::render::replayPdfTrace(drawing.trace, drawOptions().fontDirectory);
    ASSERT_EQ(result.error, "");
    EXPECT_EQ(calculate_plot::support::sha256Hex(result.pdf), want->second);

    // the EPS and PostScript files, from the same calls (tests/ps_hashes.txt: name, EPS, PostScript)
    static const std::map<std::string, std::array<std::string, 2>> psHashes = [] {
        std::map<std::string, std::array<std::string, 2>> out;
        std::istringstream list(readFile(figures().parent_path() / "ps_hashes.txt"));
        for (std::string name, eps, ps; list >> name >> eps >> ps;) out[name] = {eps, ps};
        return out;
    }();
    const auto wantPs = psHashes.find(GetParam());
    ASSERT_NE(wantPs, psHashes.end()) << "no recorded hashes of its PostScript";
    for (const bool eps : {true, false}) {
        calculate_plot::ps::FileOptions options;
        options.eps = eps, options.paper = drawing.paper, options.landscape = drawing.landscape;
        options.date = "Thu Jan 01 00:00:00 1970";
        const auto file = calculate_plot::render::replayPsTrace(drawing.trace, drawOptions().fontDirectory, options);
        ASSERT_EQ(file.error, "");
        EXPECT_EQ(calculate_plot::support::sha256Hex(file.ps), wantPs->second[eps ? 0 : 1]) << (eps ? "EPS" : "PostScript");
    }
}

// The PDF renderer's calls and the file's bytes, for the cases listed in tests/pdf_cases.txt: those
// whose trace and file are kept, to say where a difference is.
std::vector<std::string> pdfCases() {
    std::istringstream list(readFile(figures().parent_path() / "pdf_cases.txt"));
    std::vector<std::string> names;
    for (std::string name; list >> name;) names.push_back(name);
    return names;
}

std::string drawnPdfTrace(const std::string& name) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(readFile(figures() / name / "fig.json"), &error);
    EXPECT_TRUE(figure.has_value()) << error;
    if (!figure) return {};
    const auto drawing = calculate_plot::engine::drawPdf(*figure, drawOptions());
    EXPECT_TRUE(drawing.error.empty()) << drawing.error;
    return drawing.trace;
}

class PdfFigures : public testing::TestWithParam<std::string> {};

TEST_P(PdfFigures, PdfDrawCallsEqualMatplotlibs) {
    const std::string mine = drawnPdfTrace(GetParam());
    const auto got = calculate_plot::support::parseJson(mine, nullptr);
    ASSERT_TRUE(got.has_value()) << mine;
    const auto want = calculate_plot::support::parseJson(readFile(figures() / GetParam() / "pdf-trace.json"), nullptr);
    ASSERT_TRUE(want.has_value());
    EXPECT_EQ(firstDifference(*got, *want, "pdf-trace"), "");
}

TEST_P(PdfFigures, PdfBytesEqualMatplotlibs) {
    const auto result = calculate_plot::render::replayPdfTrace(drawnPdfTrace(GetParam()),
                                                               std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf");
    ASSERT_TRUE(result.error.empty()) << result.error;
    EXPECT_TRUE(result.pdf == readFile(figures() / GetParam() / "ref.pdf"));
}

// Every rcParam matplotlib has is given to a figure case, or does nothing in a figure, or is refused by its name.
TEST(EveryRcParam, IsInAFigureOrInertOrRefused) {
    using calculate_plot::rc::Params;
    std::string given;
    for (const std::string& name : cases()) given += readFile(figures() / name / "fig.json");
    std::set<std::string> covered(Params::inertKeys().begin(), Params::inertKeys().end());
    covered.insert(Params::unsupportedKeys().begin(), Params::unsupportedKeys().end());
    // Honoured where no case can show it (the recorder sets svg.hashsalt itself), or with one value and refused by name with others:
    covered.insert({"svg.hashsalt", "svg.image_inline", "pdf.fonttype", "ps.fonttype", "pdf.use14corefonts", "boxplot.bootstrap", "ps.useafm", "ps.usedistiller"});
    const auto defaults = calculate_plot::support::parseJson(readFile(fs::path(CALCULATE_PLOT_SOURCE_DIR) / "data/rcdefaults.json"), nullptr);
    ASSERT_TRUE(defaults.has_value());
    std::string missing;
    std::size_t count = 0;
    for (const auto& [key, value] : defaults->find("rcParams")->members()) {
        ++count;
        if (!covered.count(key) && given.find('"' + key + '"') == std::string::npos) missing += key + " ";
    }
    EXPECT_GT(count, 330u);
    EXPECT_EQ(missing, "");
}

TEST(EveryRcParam, ValuesNotDrawnYetAreNamed) {
    const auto errors = [](const std::string& rc, const std::string& call = R"({"on": "ax", "call": "imshow", "args": [[[1, 2], [3, 4]]]})") {
        std::string error;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": {)" + rc + R"(}, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, )" + call + "]}", &error);
        if (!figure) return error;
        const std::string fonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
        const auto svg = calculate_plot::engine::drawSvg(*figure, drawOptions());
        if (!svg.error.empty()) return svg.error;
        const auto written = calculate_plot::render::replaySvgTrace(svg.trace, fonts);
        if (!written.error.empty()) return written.error;
        const auto pdf = calculate_plot::engine::drawPdf(*figure, drawOptions());
        return pdf.error.empty() ? calculate_plot::render::replayPdfTrace(pdf.trace, fonts).error : pdf.error;
    };
    EXPECT_EQ(errors(""), "");
    EXPECT_NE(errors(R"("svg.image_inline": false)").find("svg.image_inline"), std::string::npos);
    EXPECT_NE(errors(R"("ps.fonttype": 42)").find("ps.fonttype"), std::string::npos);
    EXPECT_NE(errors(R"("pdf.use14corefonts": true)").find("pdf.use14corefonts"), std::string::npos);
    EXPECT_NE(errors(R"("boxplot.bootstrap": 100)", R"({"on": "ax", "call": "boxplot", "args": [[1, 2, 3]]})").find("bootstrap"), std::string::npos);
    for (const std::string& key : calculate_plot::rc::Params::unsupportedKeys()) {
        const std::string value = key == "text.kerning_factor" ? "6" : key == "date.epoch" ? "\"2000-01-01\"" : key == "backend" ? "\"svg\""
                                  : key == "timezone" ? "\"America/Bogota\"" : key == "figure.hooks" ? "[\"a:b\"]" : key == "font.enable_last_resort" ? "false" : key == "path.effects" ? "[1]" : "true";
        EXPECT_NE(errors('"' + key + "\": " + value).find(key), std::string::npos) << key;
    }
}

// What the PDF writer does not draw yet is refused by name, never drawn differently.
TEST(PdfFigureRefusals, WhatIsNotWrittenYetIsNamed) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(
        R"({"version": 1, "rc": {"pdf.fonttype": 42}, "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})", &error);
    ASSERT_TRUE(figure.has_value()) << error;
    EXPECT_EQ(calculate_plot::engine::drawPdf(*figure, drawOptions()).error,
              "PDF: pdf.fonttype and ps.fonttype other than 3 are not supported yet");
}

// What a PostScript file is refused for, by name; the PDF's own settings do not count.
TEST(PsFigureRefusals, WhatIsNotWrittenYetIsNamed) {
    const auto errorWith = [](const std::string& rc) {
        std::string error;
        const auto figure = calculate_plot::model::parseFigure(
            R"({"version": 1, "rc": {)" + rc + R"(}, "calls": [{"call": "subplots", "as": ["fig", "ax"]}]})", &error);
        return figure ? calculate_plot::engine::drawPs(*figure, drawOptions()).error : error;
    };
    EXPECT_EQ(errorWith(""), "");
    EXPECT_EQ(errorWith(R"("pdf.fonttype": 42)"), "");
    EXPECT_EQ(errorWith(R"("ps.fonttype": 42)"), "");
    EXPECT_EQ(errorWith(R"("ps.useafm": true)"), "PostScript: ps.useafm (the printer's own fonts) is not supported");
    EXPECT_EQ(errorWith(R"("ps.usedistiller": "ghostscript")"),
              "PostScript: ps.usedistiller is not supported: it runs another program on the file");
}

INSTANTIATE_TEST_SUITE_P(Engine, PdfFigures, testing::ValuesIn(pdfCases()),
                         [](const testing::TestParamInfo<std::string>& param) { return param.param; });

INSTANTIATE_TEST_SUITE_P(Engine, Figures, testing::ValuesIn(cases()),
                         [](const testing::TestParamInfo<std::string>& param) { return param.param; });

// The comparison itself can fail: a trace that differs in one field is reported at that field.
TEST(FigureComparison, NamesTheFirstDifferingField) {
    const auto a = calculate_plot::support::parseJson(R"({"events":[{"gc":{"linewidth":1.0}}]})", nullptr);
    const auto b = calculate_plot::support::parseJson(R"({"events":[{"gc":{"linewidth":1.25}}]})", nullptr);
    const auto z = calculate_plot::support::parseJson(R"({"events":[{"gc":{"linewidth":-0.0}}]})", nullptr);
    const auto y = calculate_plot::support::parseJson(R"({"events":[{"gc":{"linewidth":0}}]})", nullptr);
    EXPECT_EQ(firstDifference(*a, *a, "trace"), "");
    EXPECT_EQ(firstDifference(*a, *b, "trace"), "trace.events[0].gc.linewidth: 1.0 instead of 1.25");
    EXPECT_EQ(firstDifference(*z, *y, "trace"), "trace.events[0].gc.linewidth: -0.0 instead of 0");
    EXPECT_EQ(firstDifference(*y, *z, "trace"), "trace.events[0].gc.linewidth: 0 instead of -0.0");
    // the last bit counts only with the reference libm
    const auto u = calculate_plot::support::parseJson(R"({"v":-0.2218487496163563})", nullptr);
    const auto w = calculate_plot::support::parseJson(R"({"v":-0.22184874961635628})", nullptr);
    EXPECT_EQ(firstDifference(*u, *w, "t").empty(), !calculate_plot::testing_support::kReferenceLibm);
}

}  // namespace

// No rcParam is taken and then ignored: each is read by the engine when it draws figures of
// tests/figures, or is listed as changing nothing in what calculate-plot draws (Params::inertKeys),
// or as not supported yet (Params::unsupportedKeys, which take their default value only).
namespace {

// The rcParams read while drawing these cases in every format
std::set<std::string> keysRead(const std::vector<std::string>& names) {
    using calculate_plot::rc::Params;
    std::set<std::string> read;
    Params::logReads(&read);
    for (const std::string& name : names) {
        std::string error;
        const auto figure = calculate_plot::model::parseFigure(readFile(figures() / name / "fig.json"), &error);
        EXPECT_TRUE(figure.has_value()) << name << ": " << error;
        if (!figure) continue;
        calculate_plot::engine::drawAgg(*figure, drawOptions());
        calculate_plot::engine::drawSvg(*figure, drawOptions());
        calculate_plot::engine::drawPdf(*figure, drawOptions());
        calculate_plot::engine::drawPs(*figure, drawOptions());
    }
    Params::logReads(nullptr);
    return read;
}

// No figure of the corpus reads a key listed as inert: every case is in one of the parts.
class RcParamsInertKeys : public testing::TestWithParam<std::size_t> {};
constexpr std::size_t kInertParts = 12;

TEST_P(RcParamsInertKeys, AreNeverRead) {
    std::vector<std::string> part;
    const auto all = cases();
    for (std::size_t i = GetParam(); i < all.size(); i += kInertParts) part.push_back(all[i]);
    const auto read = keysRead(part);
    for (const std::string& key : calculate_plot::rc::Params::inertKeys()) EXPECT_EQ(read.count(key), 0u) << key << " is read: it is not inert";
}

INSTANTIATE_TEST_SUITE_P(Engine, RcParamsInertKeys, testing::Range(std::size_t(0), kInertParts));

}  // namespace

TEST(RcParamsCoverage, EveryKeyIsReadOrListed) {
    using calculate_plot::rc::Params;
    // These cases read every key that some case of the corpus reads. When a new key is honoured, add its case.
    const auto read = keysRead({"boxplot_rc", "colorbar_constrained", "contour_classic", "dates_minor_ticks", "hatch_list_with_none", "markers_mathtext",
                                "rc_cycle_properties", "rc_grid_axis_x", "subfigures_constrained", "suplabels_rc", "text_family_generic", "text_math_fontfamily", "three_rc", "three_saved_tight"});
    const auto& inert = Params::inertKeys();
    const auto& unsupported = Params::unsupportedKeys();
    EXPECT_TRUE(std::is_sorted(inert.begin(), inert.end()));
    EXPECT_TRUE(std::is_sorted(unsupported.begin(), unsupported.end()));
    int honoured = 0;
    for (const std::string& key : Params::defaults().keys()) {
        const bool isRead = read.count(key) != 0;
        const bool isInert = std::binary_search(inert.begin(), inert.end(), key);
        const bool isUnsupported = std::binary_search(unsupported.begin(), unsupported.end(), key);
        EXPECT_TRUE(isRead || isInert || isUnsupported) << key << " is taken and never read";
        EXPECT_FALSE(isRead && isInert) << key << " is read: it is not inert";
        EXPECT_FALSE(isInert && isUnsupported) << key;
        honoured += isRead && !isUnsupported;
    }
    EXPECT_EQ(honoured, 278);  // with the 52 that change nothing and the 9 not supported yet: 339
}
