#include "cli.hpp"

#include "calculate-plot/calculate-plot.hpp"
#include "png/png.hpp"

#include "support/json.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include <ctime>

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

struct Outcome {
    int status;
    std::string out;
    std::string err;
};

Outcome cplot(std::vector<std::string> args) {
    std::ostringstream out, err;
    const int status = calculate_plot::cli::run(args, out, err);
    return {status, out.str(), err.str()};
}

}  // namespace

TEST(Cli, Version) {
    const Outcome r = cplot({"--version"});
    EXPECT_EQ(r.status, 0);
    EXPECT_EQ(r.out, "cplot " + std::string(calculate_plot::versionString()) + "\n");
    EXPECT_EQ(r.err, "");
}

TEST(Cli, LicensesPrintsEveryNoticeVerbatim) {
    const Outcome r = cplot({"--licenses"});
    EXPECT_EQ(r.status, 0);
    std::string expected;
    for (const auto& item : calculate_plot::licenceTexts())
        expected += "==> " + std::string(item.path) + " <==\n" + std::string(item.text) + "\n";
    EXPECT_EQ(r.out, expected);
}

TEST(Cli, HelpMentionsTheLicences) {
    const Outcome r = cplot({"--help"});
    EXPECT_EQ(r.status, 0);
    EXPECT_NE(r.out.find("--licenses"), std::string::npos);
    EXPECT_NE(r.out.find("--version"), std::string::npos);
}

TEST(Cli, NoArgumentsShowsUsageAndFails) {
    const Outcome r = cplot({});
    EXPECT_EQ(r.status, 2);
    EXPECT_NE(r.err.find("usage"), std::string::npos);
}

TEST(Cli, AnUnknownOptionFails) {
    const Outcome r = cplot({"--frobnicate"});
    EXPECT_EQ(r.status, 2);
    EXPECT_NE(r.err.find("--frobnicate"), std::string::npos);
    EXPECT_EQ(r.out, "");
}

namespace {

std::string corpusFile(const std::string& name) {
    return std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/corpus/" + name;
}

std::string fileText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

std::string tempFile(const std::string& name) {
    return (std::filesystem::temp_directory_path() / ("cplot-cli-" + std::to_string(std::random_device{}()) + name)).string();
}

const std::string kFontDir = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

}  // namespace

TEST(Cli, ReplayWritesMatplotlibsPixels) {
    const std::string out = tempFile(".png");
    const Outcome r = cplot({"replay", corpusFile("line_basic/trace.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    std::string error;
    const auto got = calculate_plot::png::decodePng(fileText(out), &error);
    const auto want = calculate_plot::png::decodePng(fileText(corpusFile("line_basic/ref.png")), &error);
    ASSERT_TRUE(got && want) << error;
    EXPECT_TRUE(got->rgba == want->rgba);
    std::filesystem::remove(out);
}

TEST(Cli, ReplaySvgWritesMatplotlibsBytes) {
    const std::string out = tempFile(".svg");
    const Outcome r = cplot({"replay-svg", corpusFile("text_rotations/svg-trace.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_EQ(fileText(out), fileText(corpusFile("text_rotations/ref.svg")));
    std::filesystem::remove(out);
}

TEST(Cli, ReplayReportsAMissingFile) {
    const Outcome r = cplot({"replay", "/no/such/trace.json", tempFile(".png"), "--fonts", kFontDir});
    EXPECT_EQ(r.status, 1);
    EXPECT_NE(r.err.find("/no/such/trace.json"), std::string::npos);
}

TEST(Cli, ReplayNeedsItsArguments) {
    EXPECT_EQ(cplot({"replay"}).status, 2);
    EXPECT_EQ(cplot({"replay-svg", "a.json"}).status, 2);
}

TEST(Cli, ExportPyWritesTheScript) {
    const std::string in = tempFile(".json"), out = tempFile(".py");
    std::ofstream(in) << R"({"version":1,"calls":[{"call":"figure","as":"fig"}]})";
    const Outcome r = cplot({"export-py", in, out});
    ASSERT_EQ(r.status, 0) << r.err;
    const std::string script = fileText(out);
    EXPECT_NE(script.find("fig = plt.figure()\n"), std::string::npos) << script;
    std::filesystem::remove(in);
    std::filesystem::remove(out);
}

TEST(Cli, ExportPyRefusesABadFigure) {
    const std::string in = tempFile(".json");
    std::ofstream(in) << R"({"version":1,"calls":[{"call":"__import__"}]})";
    const Outcome r = cplot({"export-py", in, tempFile(".py")});
    EXPECT_EQ(r.status, 1);
    EXPECT_NE(r.err.find("__import__"), std::string::npos) << r.err;
    std::filesystem::remove(in);
}

namespace {

std::string figureFile(const std::string& name) {
    return std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/figures/" + name;
}

}  // namespace

// cplot draw FIGURE.json OUT --fonts DIR: the figure as Figure.savefig would write it; the kind of
// file follows OUT's ending.
TEST(Cli, DrawWritesMatplotlibsPixels) {
    const std::string out = tempFile(".png");
    const Outcome r = cplot({"draw", figureFile("savefig_tight_pad/fig.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    std::string error;
    const auto got = calculate_plot::png::decodePng(fileText(out), &error);
    const auto want = calculate_plot::png::decodePng(fileText(figureFile("savefig_tight_pad/ref.png")), &error);
    ASSERT_TRUE(got && want) << error;
    EXPECT_EQ(got->width, want->width);
    EXPECT_EQ(got->height, want->height);
    EXPECT_TRUE(got->rgba == want->rgba);
    std::filesystem::remove(out);
}

TEST(Cli, DrawWritesMatplotlibsSvgBytes) {
    const std::string out = tempFile(".svg");
    const Outcome r = cplot({"draw", figureFile("legend_basic/fig.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_EQ(fileText(out), fileText(figureFile("legend_basic/ref.svg")));
    std::filesystem::remove(out);
}

TEST(Cli, DrawWritesMatplotlibsPdfBytes) {
    const std::string out = tempFile(".pdf");
    const Outcome r = cplot({"draw", figureFile("pdf_text_basic/fig.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_TRUE(fileText(out) == fileText(figureFile("pdf_text_basic/ref.pdf")));
    std::filesystem::remove(out);
}

TEST(Cli, DrawWritesPostScript) {
    const std::string figure = fileText(figureFile("ps_landscape_a4/fig.json"));
    for (const bool eps : {true, false}) {
        const std::string out = tempFile(eps ? ".eps" : ".ps");
        const Outcome r = cplot({"draw", figureFile("ps_landscape_a4/fig.json"), out, "--fonts", kFontDir});
        ASSERT_EQ(r.status, 0) << r.err;
        std::string error;
        const std::string want = eps ? calculate_plot::drawEps(figure, kFontDir, &error) : calculate_plot::drawPs(figure, kFontDir, &error);
        EXPECT_FALSE(want.empty()) << error;
        EXPECT_TRUE(fileText(out) == want);
        std::filesystem::remove(out);
    }
}

TEST(Cli, ReplayPdfWritesMatplotlibsBytes) {
    const std::string out = tempFile(".pdf");
    const Outcome r = cplot({"replay-pdf", figureFile("pdf_text_basic/pdf-trace.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_TRUE(fileText(out) == fileText(figureFile("pdf_text_basic/ref.pdf")));
    std::filesystem::remove(out);
}

TEST(Cli, DrawWritesTheDrawCalls) {
    const std::string out = tempFile(".json");
    const Outcome r = cplot({"draw", figureFile("plot_line/fig.json"), out, "--fonts", kFontDir});
    ASSERT_EQ(r.status, 0) << r.err;
    const auto got = calculate_plot::support::parseJson(fileText(out), nullptr);
    const auto want = calculate_plot::support::parseJson(fileText(figureFile("plot_line/trace.json")), nullptr);
    ASSERT_TRUE(got && want);
    EXPECT_EQ(calculate_plot::testing_support::firstDifference(*got, *want, "trace"), "");
    std::filesystem::remove(out);
}

TEST(Cli, DrawRefusesAnotherKindOfFile) {
    const Outcome r = cplot({"draw", figureFile("plot_line/fig.json"), tempFile(".gif"), "--fonts", kFontDir});
    EXPECT_EQ(r.status, 2);
    EXPECT_NE(r.err.find(".png, .svg, .pdf, .eps, .ps or .json"), std::string::npos) << r.err;
}

TEST(Cli, DrawSaysWhatItCannotDraw) {
    const std::string in = tempFile(".json");
    std::ofstream(in) << R"({"version":1,"calls":[{"call":"subplots","as":["fig","ax"]},{"on":"ax","call":"plot_surface","args":[[1,2]]}]})";
    for (const char* ending : {".png", ".svg", ".pdf", ".eps", ".ps", ".json"}) {
        const std::string out = tempFile(ending);
        const Outcome r = cplot({"draw", in, out, "--fonts", kFontDir});
        EXPECT_EQ(r.status, 1);
        EXPECT_NE(r.err.find("ax.plot_surface"), std::string::npos) << r.err;
        EXPECT_FALSE(std::filesystem::exists(out)) << "nothing is written for a figure that cannot be drawn";
    }
    std::filesystem::remove(in);
}

// A figure of no pixels (a tiny dpi) cannot be a PNG, as in matplotlib ("cannot write empty image as
// PNG"); the SVG and the draw calls are written all the same.
TEST(Cli, DrawRefusesAPngWithoutPixels) {
    const std::string in = tempFile(".json");
    std::ofstream(in) << R"({"version":1,"rc":{"figure.dpi":0.001},"calls":[{"call":"subplots","as":["fig","ax"]}]})";
    const std::string png = tempFile(".png");
    const Outcome r = cplot({"draw", in, png, "--fonts", kFontDir});
    EXPECT_EQ(r.status, 1);
    EXPECT_NE(r.err.find("the figure has no pixels: it cannot be written as a PNG"), std::string::npos) << r.err;
    EXPECT_FALSE(std::filesystem::exists(png));
    for (const char* ending : {".svg", ".pdf", ".json"}) {
        const std::string out = tempFile(ending);
        const Outcome ok = cplot({"draw", in, out, "--fonts", kFontDir});
        EXPECT_EQ(ok.status, 0) << ok.err;
        std::filesystem::remove(out);
    }
    std::filesystem::remove(in);
}

// A marker far larger than the figure needs more rasterizer cells than Agg allows: matplotlib raises
// "Exceeded cell block limit" after about a second, and so must this (and not go on for minutes
// over cells it can no longer keep). The SVG has no such limit.
TEST(Cli, DrawStopsAtTheRasterizersCellLimit) {
    const std::string in = tempFile(".json");
    std::ofstream(in) << R"({"version":1,"rc":{"lines.markersize":12345678},"calls":[{"call":"subplots","as":["fig","ax"]},
        {"on":"ax","call":"plot","args":[[0,1],[0,1],"o"]}]})";
    const std::string png = tempFile(".png");
    double seconds = 60;
    for (int i = 0; i < 3 && seconds >= 6.0; ++i) {  // (a busy machine only makes it slower: the best of three counts)
        const std::clock_t started = std::clock();
        const Outcome r = cplot({"draw", in, png, "--fonts", kFontDir});
        seconds = double(std::clock() - started) / CLOCKS_PER_SEC;
        EXPECT_EQ(r.status, 1);
        EXPECT_NE(r.err.find("Exceeded cell block limit"), std::string::npos) << r.err;
    }
    EXPECT_LT(seconds, 6.0);  // (without the checks in the rasterizer: eight seconds, or for ever)
    EXPECT_FALSE(std::filesystem::exists(png));
    const std::string svg = tempFile(".svg");
    EXPECT_EQ(cplot({"draw", in, svg, "--fonts", kFontDir}).status, 0);
    std::filesystem::remove(svg);
    std::filesystem::remove(in);
}

TEST(Cli, DrawReportsABadFigureFile) {
    const std::string in = tempFile(".json");
    std::ofstream(in) << R"({"version":1,"calls":[{"call":"__import__"}]})";
    const Outcome r = cplot({"draw", in, tempFile(".png"), "--fonts", kFontDir});
    EXPECT_EQ(r.status, 1);
    EXPECT_NE(r.err.find("__import__"), std::string::npos) << r.err;
    std::filesystem::remove(in);
    const Outcome missing = cplot({"draw", "/no/such/fig.json", tempFile(".png"), "--fonts", kFontDir});
    EXPECT_EQ(missing.status, 1);
    EXPECT_NE(missing.err.find("/no/such/fig.json"), std::string::npos);
}

TEST(Cli, DrawNeedsItsArguments) {
    EXPECT_EQ(cplot({"draw"}).status, 2);
    EXPECT_EQ(cplot({"draw", "fig.json", "out.png"}).status, 2);
    EXPECT_EQ(cplot({"draw", "fig.json", "out.png", "--font", kFontDir}).status, 2);
    EXPECT_NE(cplot({"--help"}).out.find("draw"), std::string::npos);
    EXPECT_NE(cplot({}).err.find("cplot draw FIGURE.json"), std::string::npos);
}

namespace {

// A directory with a figure over a table, removed at the end
struct TableFiles {
    const std::filesystem::path directory = tempFile("-tables");
    const std::string figure = (directory / "fig.json").string(), data = (directory / "data.csv").string();
    TableFiles() {
        std::filesystem::create_directory(directory);
        std::ofstream(figure) << R"({"version":1,"calls":[{"call":"subplots","as":["fig","ax"]},{"on":"ax","call":"plot","args":[
            {"$column":{"table":"stars","column":"x"}},{"$expr":{"table":"stars","expression":"y * 2","subset":"x < 3"}}]}]})";
        std::ofstream(data) << "x;y\n1,5;1\n2,5;2\n";
    }
    ~TableFiles() { std::filesystem::remove_all(directory); }
    std::string in(const std::string& name) const { return (directory / name).string(); }
};

}  // namespace

TEST(Cli, DrawTakesTables) {
    const TableFiles files;
    const std::string plain = files.in("plain.json");
    std::ofstream(plain) << R"({"version":1,"calls":[{"call":"subplots","as":["fig","ax"]},{"on":"ax","call":"plot","args":[[1.5,2.5],[2,4]]}]})";
    ASSERT_EQ(cplot({"draw", plain, files.in("plain.png"), "--fonts", kFontDir}).status, 0);
    const Outcome r = cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table", "stars=" + files.data});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_EQ(r.err, "");
    EXPECT_TRUE(fileText(files.in("out.png")) == fileText(files.in("plain.png")));
    // the options may stand anywhere, and more than one table be given
    EXPECT_EQ(cplot({"draw", "--table", "a=b=" + files.data, "--table", "stars=" + files.data, files.figure, files.in("out.svg"), "--fonts", kFontDir}).status, 1);
    EXPECT_EQ(cplot({"draw", "--table", "a=" + files.data, "--table", "stars=" + files.data, files.figure, files.in("out.svg"), "--fonts", kFontDir}).status, 0);
}

TEST(Cli, TablesThatAreNotThere) {
    const TableFiles files;
    const Outcome none = cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir});
    EXPECT_EQ(none.status, 1);
    EXPECT_NE(none.err.find("plot: there is no table 'stars'"), std::string::npos) << none.err;
    EXPECT_EQ(cplot({"export-py", files.figure, files.in("fig.py")}).status, 1);
    const Outcome missing = cplot({"export-py", files.figure, files.in("fig.py"), "--table", "stars=/no/such.csv"});
    EXPECT_EQ(missing.status, 1);
    EXPECT_NE(missing.err.find("cannot read /no/such.csv"), std::string::npos) << missing.err;
    for (const char* wrong : {"stars", "=data.csv", "stars="}) EXPECT_EQ(cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table", wrong}).status, 2) << wrong;
    EXPECT_EQ(cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table"}).status, 2);
    EXPECT_NE(cplot({"--help"}).out.find("--table NAME=FILE"), std::string::npos);
}

TEST(Cli, TablesOfWorkbooksAndFitsFiles) {
    const TableFiles files;
    const std::string oracle = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/";
    std::ofstream(files.figure) << R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "plot", "args": [{"$column": {"table": "t", "column": "id"}}]}]})";
    const auto draw = [&](const std::string& file) { return cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table", "t=" + file}); };
    const std::string workbook = oracle + "workbooks/plain.xlsx", fits = oracle + "fits/binary.fits";
    const Outcome one = draw(workbook);
    EXPECT_EQ(one.status, 0);
    EXPECT_EQ(one.err, "cplot: " + workbook + ": it has 4 tables; the first is read, 'stars & more'\n");
    std::ofstream(files.figure) << R"({"version": 1, "calls": [{"call": "subplots", "as": ["fig", "ax"]}, {"on": "ax", "call": "plot", "args": [{"$column": {"table": "t", "column": "last"}}]}]})";
    const Outcome two = draw(fits);
    EXPECT_EQ(two.status, 0);
    EXPECT_NE(two.err.find("column 'complex' is left out: no column can hold its type, C\n"), std::string::npos) << two.err;
    std::ofstream(files.in("bad.fits")) << "SIMPLE  =";
    EXPECT_EQ(draw(files.in("bad.fits")).err, "cplot: " + files.in("bad.fits") + ": this file is cut short: a header has no end\n");
}

TEST(Cli, ExportPyWritesTheTables) {
    const TableFiles files;
    const Outcome r = cplot({"export-py", files.figure, files.in("fig.py"), "--table", "stars=" + files.data});
    ASSERT_EQ(r.status, 0) << r.err;
    EXPECT_EQ(fileText(files.in("stars.csv")), "x,y\n1.5,1\n2.5,2\n");
    EXPECT_NE(fileText(files.in("fig.py")).find("ax.plot(x, (y * 2)[x < 3])\n"), std::string::npos) << fileText(files.in("fig.py"));
    // again, over its own files
    EXPECT_EQ(cplot({"export-py", files.figure, files.in("fig.py"), "--table", "stars=" + files.data}).status, 0);
    // a file of that name that is not the script's is left alone
    std::ofstream(files.in("stars.csv")) << "mine";
    std::filesystem::remove(files.in("fig.py"));
    const Outcome kept = cplot({"export-py", files.figure, files.in("fig.py"), "--table", "stars=" + files.data});
    EXPECT_EQ(kept.status, 1);
    EXPECT_NE(kept.err.find("stars.csv is there already"), std::string::npos) << kept.err;
    EXPECT_EQ(fileText(files.in("stars.csv")), "mine");
    EXPECT_FALSE(std::filesystem::exists(files.in("fig.py")));
    EXPECT_EQ(cplot({"export-py", files.figure, files.in("fig.py"), "--table", "stars=" + files.data, "--inline"}).status, 0);
    EXPECT_NE(fileText(files.in("fig.py")).find("x = np.array([1.5, 2.5], dtype=float)\n"), std::string::npos);
    EXPECT_EQ(cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--inline"}).status, 2);
}

TEST(Cli, SaysWhatATableLost) {
    const TableFiles files;
    std::ofstream(files.data) << "x,y,z\n1,1,1\n2,2\n2.5,3,3?\n";
    const Outcome r = cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table", "stars=" + files.data});
    EXPECT_EQ(r.status, 0);
    EXPECT_NE(r.err.find("cplot: " + files.data + ": rows with fewer fields than columns: 1 (line 3)\n"), std::string::npos) << r.err;
    EXPECT_NE(r.err.find("cplot: " + files.data + ": column 'z' is text because of values that are not numbers: 1 (line 4)\n"), std::string::npos) << r.err;
    std::ofstream(files.data) << "x,y\n1,1\n2,2,\n1,99999999999999999999\n0,\"4\n";
    EXPECT_EQ(cplot({"draw", files.figure, files.in("out.png"), "--fonts", kFontDir, "--table", "stars=" + files.data}).err,
              "cplot: " + files.data + ": column 'y' loses digits of whole numbers that need more than 64 bits: 1 (line 4)\n" + "cplot: " + files.data +
                  ": rows with more fields than names: 1 (line 3)\n" + "cplot: " + files.data + ": a quote that is not closed: 1 (line 5)\n");
}
