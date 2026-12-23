// Derived from Matplotlib 3.11.2: lib/matplotlib/backends/_backend_pdf_ps.py (CharacterTracker) and
// lib/matplotlib/backends/backend_pdf.py (fontName, writeFonts, embedTTF for Type 3 fonts,
// _get_pdf_charprocs, _get_subset_prefix, RendererPdf's draw_text,
// draw_mathtext and _setup_textpos).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "pdf/pdf_fonts.hpp"

#include "agg/path_text.h"
#include "pdf/pdf_file.h"
#include "support/set_hash.hpp"

#include <freetype/tttables.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <tuple>

namespace calculate_plot::pdf {

// --- CharacterTracker -----------------------------------------------------------------------------

CharacterTracker::Code CharacterTracker::trackGlyph(const std::string& file, const std::u32string& chars,
                                                    unsigned glyph) {
    constexpr std::size_t kSubsetSize = 256;  // _FONT_MAX_GLYPH[3]
    Font& font = fonts_[file];
    if (const auto known = font.forward.find({chars, glyph}); known != font.forward.end()) return known->second;
    const char32_t charcode = chars.empty() ? 0 : chars[0];
    auto& subsets = font.subsets;
    const auto taken = [&] {
        return std::any_of(subsets[0].begin(), subsets[0].end(), [&](const auto& c) { return c.first == charcode; });
    };
    Code code{0, unsigned(charcode)};
    // Glyphs of several characters always go to the later subsets, as characters outside the first block
    // do, and those whose code already stands for another glyph.
    if (chars.size() > 1 || charcode >= kSubsetSize || taken()) {
        if (subsets.size() == 1 || subsets.back().size() == kSubsetSize) subsets.emplace_back();
        code = {int(subsets.size()) - 1, unsigned(subsets.back().size())};
    }
    subsets[std::size_t(code.subset)].emplace_back(code.charcode, glyph);
    font.forward[{chars, glyph}] = code;
    font.inverse[{code.subset, code.charcode}] = chars;
    return code;
}

const CharacterTracker::Subset& CharacterTracker::used(const std::string& file, int subset) const {
    return fonts_.at(file).subsets[std::size_t(subset)];
}

const std::u32string& CharacterTracker::toUnicode(const std::string& file, int subset, unsigned charcode) const {
    return fonts_.at(file).inverse.at({subset, charcode});
}

// --- PdfFile: the fonts ---------------------------------------------------------------------------

std::string PdfFile::fontName(const std::string& file, int subset) {
    for (const auto& f : fontNames_)
        if (f.file == file && f.subset == subset) return f.name;
    fontNames_.push_back({file, subset, reprName("F" + std::to_string(fontNames_.size() + 1))});
    return fontNames_.back().name;
}

void PdfFile::writeFonts() {
    // (matplotlib's fonts are in one directory: their paths sort as their file names)
    std::vector<FontName> names = fontNames_;
    std::sort(names.begin(), names.end(), [](const FontName& a, const FontName& b) {
        return std::tie(a.file, a.subset) < std::tie(b.file, b.subset);
    });
    Dict dict;
    for (const auto& f : names) {
        dict.emplace_back(f.name.substr(1), reprRef(embedTTF(f.file, f.subset)));
        if (!error.empty()) return;
    }
    writeObject(fontObject_, reprDict(dict));
}

namespace {

// _get_subset_prefix: six capitals from the hash of the set of glyphs, then "+"
std::string subsetPrefix(const CharacterTracker::Subset& charmap) {
    std::vector<std::uint64_t> glyphs;
    for (const auto& c : charmap) glyphs.push_back(c.second);
    std::string digits;  // in base 26, the last first
    std::uint64_t n = support::frozensetHash(glyphs);
    do {
        digits += char('A' + n % 26);
        n /= 26;
    } while (n);
    std::reverse(digits.begin(), digits.end());
    return digits.substr(0, 6) + "+";
}

std::string utf16Hex(const std::u32string& chars) {
    std::string out;
    const auto unit = [&](unsigned u) {
        char hex[8];
        std::snprintf(hex, sizeof hex, "%04x", u);
        out += hex;
    };
    for (char32_t c : chars) {
        if (c >= 0x10000) {
            c -= 0x10000;
            unit(0xD800 + unsigned(c >> 10));
            unit(0xDC00 + unsigned(c & 0x3FF));
        } else {
            unit(unsigned(c));
        }
    }
    return out;
}

const char* const kUnicodeCmapStart = R"(/CIDInit /ProcSet findresource begin
12 dict begin
begincmap
/CIDSystemInfo
<< /Registry (Adobe)
   /Ordering (UCS)
   /Supplement 0
>> def
/CMapName /Adobe-Identity-UCS def
/CMapType 2 def
1 begincodespacerange
<0000> <ffff>
endcodespacerange
)";
const char* const kUnicodeCmapEnd = R"(
endbfrange
endcmap
CMapName currentdict /CMap defineresource pop
end
end)";

}  // namespace

int PdfFile::embedTTF(const std::string& file, int subset) {
    FT2Font* font = fonts ? fonts->get({file}) : nullptr;
    if (!font) {
        if (error.empty()) error = fonts ? fonts->error : "no fonts for the PDF file";
        return 0;
    }
    const FT_Face face = font->get_face();
    const double upe = double(face->units_per_EM);
    // font coordinates to PDF glyph coordinates (1/1000 of the em): to the nearest, or away from zero
    const auto cvt = [&](double length) { return reprInt(text::pythonRound(length / upe * 1000)); };
    const auto cvtOut = [&](double length) {
        const double value = length / upe * 1000;
        return reprInt(static_cast<long long>(value < 0 ? std::floor(value) : std::ceil(value)));
    };
    CharacterTracker::Subset charmap = characterTracker.used(file, subset);

    const char* postscriptName = FT_Get_Postscript_Name(face);
    std::string name = subsetPrefix(charmap) + (postscriptName ? postscriptName : "UNAVAILABLE");
    for (char& c : name)
        if (static_cast<unsigned char>(c) >= 0x80) c = '?';  // .encode('ascii', 'replace')
    const std::string psName = reprName(name);
    const auto* pclt = static_cast<const TT_PCLT*>(FT_Get_Sfnt_Table(face, FT_SFNT_PCLT));
    const auto* post = static_cast<const TT_Postscript*>(FT_Get_Sfnt_Table(face, FT_SFNT_POST));
    int flags = 1 << 5;  // not symbolic
    if (face->face_flags & FT_FACE_FLAG_FIXED_WIDTH) flags |= 1 << 0;
    if (face->style_flags & FT_STYLE_FLAG_ITALIC) flags |= 1 << 6;
    const std::string bbox = reprList({cvtOut(double(face->bbox.xMin)), cvtOut(double(face->bbox.yMin)),
                                       cvtOut(double(face->bbox.xMax)), cvtOut(double(face->bbox.yMax))});
    Dict descriptor{{"Type", reprName("FontDescriptor")},
                    {"FontName", psName},
                    {"Flags", reprInt(flags)},
                    {"FontBBox", bbox},
                    {"Ascent", cvtOut(face->ascender)},
                    {"Descent", cvtOut(face->descender)},
                    {"CapHeight", cvtOut(pclt ? pclt->CapHeight : 0)},
                    {"XHeight", cvt(pclt ? pclt->xHeight : 0)},
                    // (the fraction's bits of the 16.16 number, as matplotlib writes it)
                    {"ItalicAngle", reprInt(post ? static_cast<long long>(post->italicAngle & 0xffff) : 0)},
                    {"StemV", reprInt(0)}};

    // embedTTFType3
    const int widthsObject = reserveObject(), fontdescObject = reserveObject(), fontdictObject = reserveObject(),
              charprocsObject = reserveObject(), toUnicodeObject = reserveObject();
    const CharacterTracker::Subset used = charmap;  // in the order the glyphs came
    std::sort(charmap.begin(), charmap.end());
    const unsigned firstchar = charmap.front().first, lastchar = charmap.back().first;

    std::vector<std::string> widths;
    long long maxWidth = 0;
    std::size_t next = 0;
    for (unsigned c = firstchar; c <= lastchar; ++c) {
        const unsigned glyph = charmap[next].first == c ? charmap[next++].second : 0;
        font->load_glyph(glyph, FT_LOAD_NO_SCALE | FT_LOAD_NO_HINTING);
        if (!font->error.empty()) break;
        const long long width = text::pythonRound(double(face->glyph->metrics.horiAdvance) / upe * 1000);
        maxWidth = widths.empty() ? width : std::max(maxWidth, width);
        widths.push_back(reprInt(width));
    }
    descriptor.emplace_back("MaxWidth", reprInt(maxWidth));

    std::vector<std::string> differences;
    long long last = -2;
    for (const auto& [code, glyph] : charmap) {
        if (code != last + 1) differences.push_back(reprInt(code));
        differences.push_back(reprName(font->get_glyph_name(glyph)));
        last = code;
    }

    // _get_pdf_charprocs: the glyphs' outlines, by name (the last of a name counts)
    std::map<std::string, std::string> procs;
    const double conv = 1000 / upe;
    for (const auto& [code, glyph] : used) {
        font->load_glyph(glyph, FT_LOAD_NO_SCALE);
        if (!font->error.empty()) break;
        FT_BBox box;
        FT_Glyph_Get_CBox(font->get_glyphs().back(), FT_GLYPH_BBOX_SUBPIXELS, &box);
        std::string proc;
        for (const long long v : {text::pythonRound(double(face->glyph->metrics.horiAdvance) * conv), 0LL,
                                  static_cast<long long>(std::floor(double(box.xMin) * conv)),
                                  static_cast<long long>(std::floor(double(box.yMin) * conv)),
                                  static_cast<long long>(std::ceil(double(box.xMax) * conv)),
                                  static_cast<long long>(std::ceil(double(box.yMax) * conv))})
            proc += std::to_string(v) + " ";
        proc += "d1\n";
        auto vertices = std::make_shared<std::vector<double>>();
        auto codes = std::make_shared<std::vector<unsigned char>>();
        font->get_path(*vertices, *codes);
        for (double& v : *vertices) v = std::nearbyint(v * 64 * conv);  // back to TrueType's units, rounded
        mpl::PathIterator path(vertices, codes, false, 0.0);
        agg::trans_affine identity;
        agg::rect_d noClip(0.0, 0.0, 0.0, 0.0);
        // no code for quadratic curves: they become cubic ones
        static const std::array<std::string, 5> operators{"m", "l", "", "c", "h"};
        if (!convert_to_string(path, identity, noClip, false, SketchParams{0.0, 0.0, 0.0}, 0, operators, true, proc) &&
            error.empty())
            error = "Malformed path codes";
        procs[font->get_glyph_name(glyph)] = proc + "f";
    }
    if (!font->error.empty()) {
        if (error.empty()) error = file + ": " + font->error;
        return 0;
    }
    font->clear();
    Dict charprocs;
    for (const auto& [glyphName, proc] : procs) {
        const int ob = reserveObject();
        outputStream(ob, proc);
        charprocs.emplace_back(glyphName, reprRef(ob));
    }

    // generate_unicode_cmap: one bfrange for each run of codes
    std::vector<std::string> ranges;
    for (std::size_t i = 0; i < charmap.size();) {
        std::size_t end = i;
        while (end + 1 < charmap.size() && charmap[end + 1].first == charmap[end].first + 1) ++end;
        char codes[24];
        std::snprintf(codes, sizeof codes, "<%02x> <%02x> [", charmap[i].first, charmap[end].first);
        std::string range = codes;
        for (std::size_t k = i; k <= end; ++k)
            range += (k > i ? " <" : "<") + utf16Hex(characterTracker.toUnicode(file, subset, charmap[k].first)) + ">";
        ranges.push_back(range + "]");
        i = end + 1;
    }
    std::string cmap = kUnicodeCmapStart + std::to_string(ranges.size()) + " beginbfrange\n";
    for (std::size_t i = 0; i < ranges.size(); ++i) cmap += (i ? "\n" : "") + ranges[i];
    cmap += kUnicodeCmapEnd;

    const auto num = [&](double v) { return reprNumber(v, &error); };
    writeObject(fontdictObject,
                reprDict({{"Type", reprName("Font")},
                          {"BaseFont", psName},
                          {"FirstChar", reprInt(firstchar)},
                          {"LastChar", reprInt(lastchar)},
                          {"FontDescriptor", reprRef(fontdescObject)},
                          {"Subtype", reprName("Type3")},
                          {"Name", psName},
                          {"FontBBox", bbox},
                          {"FontMatrix", reprList({num(.001), reprInt(0), reprInt(0), num(.001), reprInt(0), reprInt(0)})},
                          {"CharProcs", reprRef(charprocsObject)},
                          {"Encoding", reprDict({{"Type", reprName("Encoding")}, {"Differences", reprList(differences)}})},
                          {"Widths", reprRef(widthsObject)},
                          {"ToUnicode", reprRef(toUnicodeObject)}}));
    writeObject(fontdescObject, reprDict(descriptor));
    writeObject(widthsObject, reprList(widths));
    writeObject(charprocsObject, reprDict(charprocs));
    outputStream(toUnicodeObject, cmap);
    return fontdictObject;
}

// --- RendererPdf: text ----------------------------------------------------------------------------

void RendererPdf::concatRotation(double x, double y, double angle) {
    const double a = angle * (3.14159265358979323846 / 180.0);  // math.radians
    file_.output({num(std::cos(a)), num(std::sin(a)), num(-std::sin(a)), num(std::cos(a)), num(x), num(y), "cm"});
}

void RendererPdf::drawText(DrawGc& gc, double x, double y, const std::string& s, const std::vector<std::string>& fonts,
                           double size, double angle, const std::optional<std::vector<std::string>>& features,
                           const std::optional<text::Language>& language) {
    if (gc.url && error.empty()) error = "links in PDF are not supported yet";
    checkGc(gc, gc.rgbIsNone ? std::nullopt : std::optional(gc.state.rgb));
    const auto glyphs = text::layoutItems(*file_.fonts, fonts, s, size, 72, FT_LOAD_NO_HINTING, features, language,
                                          error, locale_);
    if (!error.empty()) return;

    // the rotation and the translation as one matrix up front
    file_.output({"q"});
    concatRotation(x, y, angle);

    // the text is written in chunks of one font subset, each a list of strings with the kerns between them
    std::vector<std::string> chunk;  // reprs of kerns and strings
    std::string run;                 // the codes since the last kern
    const auto endRun = [&] {
        if (!run.empty()) chunk.push_back(reprBytes(run));
        run.clear();
    };
    const auto flush = [&] {
        endRun();
        if (!chunk.empty()) file_.output({reprList(chunk), "TJ"});
        chunk.clear();
    };
    const FT2Font* prevFont = nullptr;
    int prevSubset = 0;
    double prevStartX = 0;
    file_.output({"BT"});
    for (const auto& item : glyphs) {
        const std::string file = file_.fonts->nameOf(item.ft_object);
        const auto code = file_.characterTracker.trackGlyph(file, item.character, unsigned(item.glyph_index));
        if (item.ft_object != prevFont || code.subset != prevSubset) {
            flush();
            file_.output({file_.fontName(file, code.subset), num(size), "Tf"});
            file_.output({num(item.x - prevStartX), reprInt(0), "Td"});
            prevFont = item.ft_object, prevSubset = code.subset;
            prevStartX = item.x;
        }
        if (item.y != 0) {
            flush();
            file_.output({num(item.y), "Ts"});
        }
        if (item.prev_kern != 0) {
            endRun();
            chunk.push_back(num(-1000 * item.prev_kern / size));  // (text space: 1/1000 of the font size)
        }
        run += char(static_cast<unsigned char>(code.charcode));
        if (item.y != 0) {
            flush();
            file_.output({reprInt(0), "Ts"});
        }
    }
    flush();
    file_.output({"ET"});
    file_.output({"Q"});
}

void RendererPdf::drawMathtext(DrawGc& gc, double x, double y, double angle, const std::vector<MathGlyph>& glyphs,
                               const std::vector<std::array<double, 4>>& rects) {
    if (gc.url && error.empty()) error = "links in PDF are not supported yet";
    const auto color = gc.rgbIsNone ? std::nullopt : std::optional(gc.state.rgb);
    checkGc(gc, color);  // (draw_text's)
    // a global transformation matrix for the whole expression
    file_.output({"q"});
    concatRotation(x, y, angle);
    checkGc(gc, gc.state.rgb);
    std::optional<std::tuple<std::string, int, double>> prevFont;
    double oldx = 0, oldy = 0;
    file_.output({"BT"});
    for (const auto& g : glyphs) {
        const auto code = file_.characterTracker.trackGlyph(g.file, std::u32string(1, g.character), g.index);
        file_.output({num(g.ox - oldx), num(g.oy - oldy), "Td"});
        oldx = g.ox, oldy = g.oy;
        const std::tuple<std::string, int, double> font{g.file, code.subset, g.size};
        if (font != prevFont) {
            file_.output({file_.fontName(g.file, code.subset), num(g.size), "Tf"});
            prevFont = font;
        }
        file_.output({reprBytes(std::string(1, char(static_cast<unsigned char>(code.charcode)))), "Tj"});
    }
    file_.output({"ET"});
    // the horizontal lines of the layout
    for (const auto& r : rects)
        file_.output({"q", num(r[0]), num(r[1]), num(r[2]), num(r[3]), "re", "f", "Q"});
    file_.output({"Q"});
}

}  // namespace calculate_plot::pdf
