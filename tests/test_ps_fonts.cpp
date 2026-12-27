// The fonts of PostScript files: the TrueType subset that a Type 42 font embeds is read back with FreeType, and has the
// outlines and advances of the font it was made from.
#include "engine/engine.hpp"
#include "model/figure_model.hpp"
#include "render/ps_replay.hpp"
#include "text/truetype_subset.hpp"

#include <gtest/gtest.h>

#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

const std::string kFonts = std::string(CALCULATE_PLOT_SOURCE_DIR) + "/fonts/ttf";

struct FreeType {
    FT_Library library = nullptr;
    FreeType() { EXPECT_EQ(FT_Init_FreeType(&library), 0); }
    ~FreeType() { FT_Done_FreeType(library); }
};

// A glyph's points, contours and advance, in the font's units
std::vector<long> outline(FT_Face face, unsigned glyph) {
    EXPECT_EQ(FT_Load_Glyph(face, glyph, FT_LOAD_NO_SCALE), 0) << glyph;
    const FT_Outline& o = face->glyph->outline;
    std::vector<long> out{face->glyph->metrics.horiAdvance, long(o.n_contours)};
    for (int i = 0; i < o.n_points; ++i) out.insert(out.end(), {o.points[i].x, o.points[i].y, long(o.tags[i] & 3)});
    return out;
}

TEST(TrueTypeSubset, HasTheGlyphsOfItsFont) {
    const FreeType ft;
    int fonts = 0;
    for (const auto& entry : fs::directory_iterator(kFonts)) {
        if (entry.path().extension() != ".ttf") continue;
        ++fonts;
        const std::string name = entry.path().filename().string();
        FT_Face face = nullptr;
        ASSERT_EQ(FT_New_Face(ft.library, entry.path().string().c_str(), 0, &face), 0) << name;
        // some glyphs all along the font (composite ones among them), those it has
        std::vector<unsigned> glyphs;
        for (unsigned g = 3; long(g) < face->num_glyphs && g < 2000; g += 1 + g / 8) glyphs.push_back(g);
        if (const unsigned accented = FT_Get_Char_Index(face, 0xE9)) glyphs.push_back(accented);
        const auto subset = calculate_plot::text::trueTypeSubset(face, glyphs);
        ASSERT_FALSE(subset.data.empty()) << name;
        // its directory: how many tables, the largest power of two in that (times 16) and its exponent, and what is left
        const auto at = [&](std::size_t i) { return unsigned(static_cast<unsigned char>(subset.data[i])) << 8 | static_cast<unsigned char>(subset.data[i + 1]); };
        const unsigned tables = at(4);
        unsigned power = 1, exponent = 0;
        for (; power * 2 <= tables; power *= 2) ++exponent;
        EXPECT_EQ(at(6), power * 16) << name;
        EXPECT_EQ(at(8), exponent) << name;
        EXPECT_EQ(at(10), tables * 16 - power * 16) << name;
        for (const char* tag : {"cvt ", "fpgm", "prep"}) {  // the hinting programs, when the font has them
            FT_ULong size = 0;
            const bool has = FT_Load_Sfnt_Table(face, FT_MAKE_TAG(tag[0], tag[1], tag[2], tag[3]), 0, nullptr, &size) == 0 && size > 0;
            EXPECT_EQ(subset.data.substr(12, 16 * tables).find(tag) != std::string::npos, has) << name << " " << tag;
        }
        FT_Face again = nullptr;
        ASSERT_EQ(FT_New_Memory_Face(ft.library, reinterpret_cast<const FT_Byte*>(subset.data.data()), FT_Long(subset.data.size()), 0, &again), 0)
            << name;
        EXPECT_EQ(again->num_glyphs >= FT_Long(*std::max_element(glyphs.begin(), glyphs.end())) + 1, true) << name;
        for (const unsigned g : glyphs) EXPECT_EQ(outline(again, g), outline(face, g)) << name << " glyph " << g;
        EXPECT_EQ(outline(again, 0), outline(face, 0)) << name;
        FT_Done_Face(again);
        FT_Done_Face(face);
    }
    EXPECT_GT(fonts, 30);
}

TEST(TrueTypeSubset, LeavesTheOtherGlyphsEmpty) {
    const FreeType ft;
    FT_Face face = nullptr, again = nullptr;
    ASSERT_EQ(FT_New_Face(ft.library, (kFonts + "/DejaVuSans.ttf").c_str(), 0, &face), 0);
    const unsigned a = FT_Get_Char_Index(face, 'a'), b = FT_Get_Char_Index(face, 'b');
    const auto subset = calculate_plot::text::trueTypeSubset(face, {b});
    ASSERT_EQ(FT_New_Memory_Face(ft.library, reinterpret_cast<const FT_Byte*>(subset.data.data()), FT_Long(subset.data.size()), 0, &again), 0);
    EXPECT_EQ(again->num_glyphs, FT_Long(b) + 1);
    ASSERT_EQ(FT_Load_Glyph(again, a, FT_LOAD_NO_SCALE), 0);
    EXPECT_EQ(again->glyph->outline.n_points, 0);
    EXPECT_NE(FT_Load_Glyph(again, FT_Get_Char_Index(face, 'c'), FT_LOAD_NO_SCALE), 0);
    // the whole file adds up to the number the format asks for, and it is cut only where a table or a glyph begins
    unsigned sum = 0;
    for (std::size_t i = 0; i + 4 <= subset.data.size(); i += 4)
        for (std::size_t k = 0; k < 4; ++k) sum += unsigned(static_cast<unsigned char>(subset.data[i + k])) << (24 - 8 * k);
    EXPECT_EQ(sum, 0xB1B0AFBAu);
    EXPECT_EQ(subset.data.size() % 4, 0u);
    EXPECT_EQ(subset.breakpoints.back(), subset.data.size());
    for (const std::size_t at : subset.breakpoints) EXPECT_EQ(at % 4, 0u);
    FT_Done_Face(again);
    FT_Done_Face(face);
}

TEST(PsFonts, Type42FontsAreWritten) {
    std::string error;
    const auto figure = calculate_plot::model::parseFigure(
        R"({"version": 1, "rc": {"ps.fonttype": 42}, "calls": [{"call": "subplots", "as": ["fig", "ax"]},
            {"on": "ax", "call": "set_title", "args": ["Aé $x^2$"]}]})", &error);
    ASSERT_TRUE(figure.has_value()) << error;
    calculate_plot::engine::DrawOptions options;
    options.fontDirectory = kFonts;
    const auto drawing = calculate_plot::engine::drawPs(*figure, options);
    ASSERT_EQ(drawing.error, "");
    EXPECT_EQ(drawing.fonttype, 42);
    calculate_plot::ps::FileOptions page;
    page.fonttype = drawing.fonttype;
    const auto file = calculate_plot::render::replayPsTrace(drawing.trace, kFonts, page);
    ASSERT_EQ(file.error, "");
    EXPECT_EQ(file.ps.find("/FontType 3 def"), std::string::npos);
    EXPECT_NE(file.ps.find("/FontType 42 def"), std::string::npos);
    EXPECT_NE(file.ps.find("/FontName /DejaVuSans-Oblique-0 def"), std::string::npos);
    EXPECT_NE(file.ps.find("/FullName (DejaVu Sans) def"), std::string::npos);
    EXPECT_NE(file.ps.find("/eacute glyphshow"), std::string::npos);
    // what the font says of itself, as matplotlib writes it (its FontBBox is in the font's units there, and in the font's own space here)
    for (const char* said : {"%!PS-TrueTypeFont-1.0-2.3499908\n", "/FullName (DejaVu Sans Oblique) def\n/FamilyName (DejaVu Sans) def\n/Version (Version 2.35) def\n/ItalicAngle -11.0 def\n/isFixedPitch false def",
                             "/UnderlinePosition -130 def\n/UnderlineThickness 90 def\n", "/FontBBox [-1.021 -0.463 1.793 1.232] def\n"})
        EXPECT_NE(file.ps.find(said), std::string::npos) << said;
    // every string of the font's bytes is short enough, of whole bytes, and ends with a zero
    std::size_t strings = 0;
    for (std::size_t at = file.ps.find("/sfnts["); at != std::string::npos; at = file.ps.find("/sfnts[", at + 1)) {
        const std::string array = file.ps.substr(at, file.ps.find("]def", at) - at);
        for (std::size_t from = array.find('<'); from != std::string::npos; from = array.find('<', from + 1)) {
            std::string hex = array.substr(from + 1, array.find('>', from) - from - 1);
            hex.erase(std::remove(hex.begin(), hex.end(), '\n'), hex.end());
            EXPECT_EQ(hex.size() % 2, 0u);
            EXPECT_LE(hex.size() / 2, 65535u);
            EXPECT_EQ(hex.substr(hex.size() - 2), "00");
            ++strings;
        }
    }
    EXPECT_GE(strings, 2u);
}

}  // namespace
