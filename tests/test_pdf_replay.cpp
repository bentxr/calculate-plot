// The PDF writer against matplotlib's: replaying a trace recorded from matplotlib's PDF renderer
// (tests/figures/<case>/pdf-trace.json, by tools/oracle/make_figures.py) writes the same bytes as
// matplotlib wrote (ref.pdf), for every case listed in tests/pdf_cases.txt.
#include "render/pdf_replay.hpp"
#include "render/replay.hpp"
#include "support/json.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

fs::path figures() { return fs::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/figures"; }

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream s;
    s << in.rdbuf();
    return s.str();
}

std::vector<std::string> pdfCases() {
    std::istringstream list(readFile(figures().parent_path() / "pdf_cases.txt"));
    std::vector<std::string> names;
    for (std::string name; list >> name;) names.push_back(name);
    return names;
}

class PdfReplay : public testing::TestWithParam<std::string> {};

TEST_P(PdfReplay, BytesEqualMatplotlibs) {
    const auto result = calculate_plot::render::replayPdfTrace(readFile(figures() / GetParam() / "pdf-trace.json"),
                                                               std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf");
    ASSERT_EQ(result.error, "");
    const std::string want = readFile(figures() / GetParam() / "ref.pdf");
    EXPECT_EQ(result.pdf.size(), want.size());
    EXPECT_TRUE(result.pdf == want);
}

INSTANTIATE_TEST_SUITE_P(Figures, PdfReplay, testing::ValuesIn(pdfCases()),
                         [](const testing::TestParamInfo<std::string>& p) { return p.param; });

TEST(PdfReplay, EveryListedCaseHasItsReferences) {
    for (const auto& name : pdfCases()) {
        EXPECT_TRUE(fs::exists(figures() / name / "pdf-trace.json")) << name;
        EXPECT_TRUE(fs::exists(figures() / name / "ref.pdf")) << name;
    }
}

// A trace may come from anywhere: what is missing or is of another kind is reported, or drawn when it may be left
// out, and never crashes. One event of each kind, with each field (also the graphics context's) removed, made null,
// a text, a negative number, and an empty list.
TEST(PdfReplay, DamagedEventsAreReportedNeverCrash) {
    using calculate_plot::render::toJson;
    const std::string fonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";
    const auto objectWith = [](const calculate_plot::support::Json& object, const std::string& key, const std::string& value) {
        std::string json = "{";
        for (const auto& [k, v] : object.members()) {
            if (k == key && value.empty()) continue;
            json += (json.size() > 1 ? ",\"" : "\"") + k + "\":" + (k == key ? value : toJson(v));
        }
        return json + "}";
    };
    std::set<std::string> kinds;
    for (const std::string& name : pdfCases()) {
        const auto trace = calculate_plot::support::parseJson(readFile(figures() / name / "pdf-trace.json"), nullptr);
        ASSERT_TRUE(trace.has_value()) << name;
        std::string begin;  // the page, before any event but itself
        const auto replay = [&](const std::string& event) {
            const std::string events = "[" + begin + event + "]";
            return calculate_plot::render::replayPdfTrace(objectWith(*trace, "events", events), fonts).error;
        };
        for (const auto& event : trace->find("events")->items()) {
            const std::string op = event.find("op")->asString();
            if (!kinds.insert(op).second) continue;
            begin = op == "begin" ? "" : toJson(trace->find("events")->items()[0]) + ",";
            EXPECT_EQ(replay(toJson(event)), "") << name << ": " << op;  // (whole, it is drawn)
            for (const auto& member : event.members()) {
                const std::string& key = member.first;
                if (!(op == "draw_path" && key == "simplify")) {  // (worked out again for a PDF)
                    EXPECT_NE(replay(objectWith(event, key, "")), "") << name << ": " << op << " without " << key;
                }
                for (const char* value : {"null", "\"x\"", "-7", "[]", "{}"}) replay(objectWith(event, key, value));
            }
            if (const auto* gc = event.find("gc"); gc && gc->isObject())
                for (const auto& member : gc->members())
                    for (const char* value : {"", "null", "\"x\"", "-7", "[]", "{}"})
                        replay(objectWith(event, "gc", objectWith(*gc, member.first, value)));
            if (const auto* path = event.find("path"); path && path->isObject()) {
                std::string tooMany = "[1";  // one code more than the vertices
                for (std::size_t i = 0; i < path->find("vertices")->size() / 2; ++i) tooMany += ",2";
                tooMany += "]";
                EXPECT_NE(replay(objectWith(event, "path", objectWith(*path, "codes", tooMany))), "") << name << ": " << op;
                EXPECT_NE(replay(objectWith(event, "path", objectWith(*path, "codes", "3"))), "") << name << ": " << op;
                EXPECT_NE(replay(objectWith(event, "path", objectWith(*path, "vertices", "[1]"))), "") << name << ": " << op;
            }
        }
    }
    EXPECT_GE(kinds.size(), 7u);
}

}  // namespace
