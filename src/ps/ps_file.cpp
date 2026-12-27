// Derived from Matplotlib 3.11.2: lib/matplotlib/backends/backend_ps.py (_nums_to_str, _font_to_ps_type3, _serialize_type42,
// _generate_sfnts, RendererPS,
// FigureCanvasPS._print_figure, _get_bbox_header, _psDefs, papersize).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "ps/ps_file.hpp"

#include "agg/path_text.h"
#include "support/pyformat.hpp"
#include "text/truetype_subset.hpp"

#include <freetype/ftsnames.h>
#include <freetype/tttables.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <memory>

namespace calculate_plot::ps {

namespace {

// f"{x:g}"
std::string general(double x) {
    char buffer[40];
    return {buffer, std::to_chars(buffer, buffer + sizeof buffer, x, std::chars_format::general, 6).ptr};
}

std::string num(double x) { return numsToStr({x}); }

std::string strip(const std::string& s) {
    const auto first = s.find_first_not_of(" \n");
    return first == std::string::npos ? std::string() : s.substr(first, s.find_last_not_of(" \n") - first + 1);
}

// bytes.hex("\n", -64): the digits, 64 bytes on a line
std::string hexLines(const std::string& data) {
    static const char* const digits = "0123456789abcdef";
    std::string out;
    out.reserve(data.size() * 2 + data.size() / 64);
    for (std::size_t i = 0; i < data.size(); ++i) {
        if (i && i % 64 == 0) out += '\n';
        const unsigned char c = static_cast<unsigned char>(data[i]);
        out += digits[c >> 4];
        out += digits[c & 15];
    }
    return out;
}

bool isTransparent(const std::optional<std::vector<double>>& rgba) {
    return !rgba || (rgba->size() == 4 && (*rgba)[3] == 0);
}

std::string colorCmd(const std::vector<double>& c) {
    return c[0] == c[1] && c[1] == c[2] ? num(c[0]) + " setgray" : numsToStr({c[0], c[1], c[2]}) + " setrgbcolor";
}

std::string linejoinCmd(const std::string& style) {
    return std::string(style == "miter" ? "0" : style == "round" ? "1" : "2") + " setlinejoin\n";
}

std::string linecapCmd(const std::string& style) {
    return std::string(style == "butt" ? "0" : style == "round" ? "1" : "2") + " setlinecap\n";
}

struct Paper {
    const char* name;
    double width, height;  // inches
};
constexpr Paper kPapers[] = {
    {"letter", 8.5, 11},    {"legal", 8.5, 14},     {"ledger", 11, 17},     {"a0", 33.11, 46.81}, {"a1", 23.39, 33.11},
    {"a2", 16.54, 23.39},   {"a3", 11.69, 16.54},   {"a4", 8.27, 11.69},    {"a5", 5.83, 8.27},   {"a6", 4.13, 5.83},
    {"a7", 2.91, 4.13},     {"a8", 2.05, 2.91},     {"a9", 1.46, 2.05},     {"a10", 1.02, 1.46},  {"b0", 40.55, 57.32},
    {"b1", 28.66, 40.55},   {"b2", 20.27, 28.66},   {"b3", 14.33, 20.27},   {"b4", 10.11, 14.33}, {"b5", 7.16, 10.11},
    {"b6", 5.04, 7.16},     {"b7", 3.58, 5.04},     {"b8", 2.51, 3.58},     {"b9", 1.76, 2.51},   {"b10", 1.26, 1.76}};

// The procedures every file defines (_psDefs)
constexpr const char* kDefinitions[] = {"/_d { bind def } bind def", "/m { moveto } _d",    "/l { lineto } _d",
                                        "/r { rlineto } _d",         "/c { curveto } _d",   "/cl { closepath } _d",
                                        "/ce { closepath eofill } _d", "/sc { setcachedevice } _d"};

}  // namespace

std::string numsToStr(const std::vector<double>& numbers) {
    std::string out;
    for (const double x : numbers) {
        std::string s = support::fixed(x, 3);
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
        out += (out.empty() ? "" : " ") + s;
    }
    return out;
}

RendererPs::RendererPs(double width, double height, double imageDpi, text::FontCache& fonts, std::string locale, int fonttype)
    : width_(width),
      height_(height),
      imageDpi_(imageDpi),
      fonts_(fonts),
      locale_(std::move(locale)),
      fonttype_(fonttype),
      characterTracker_(fonttype == 42 ? 65536 : 256) {}

// --- The state --------------------------------------------------------------------------------------

void RendererPs::setColor(const std::vector<double>& rgb, bool store) {
    const Color c{rgb[0], rgb[1], rgb[2]};
    if (color_ == c) return;
    out_ += colorCmd(rgb) + "\n";
    if (store) color_ = c;
}

void RendererPs::setLinewidth(double linewidth) {
    if (linewidth_ == linewidth) return;
    out_ += num(linewidth) + " setlinewidth\n";
    linewidth_ = linewidth;
}

void RendererPs::setLinejoin(const std::string& joinstyle) {
    if (linejoin_ == joinstyle) return;
    out_ += linejoinCmd(joinstyle);
    linejoin_ = joinstyle;
}

void RendererPs::setLinecap(const std::string& capstyle) {
    if (linecap_ == capstyle) return;
    out_ += linecapCmd(capstyle);
    linecap_ = capstyle;
}

void RendererPs::setLinedash(double offset, const std::optional<std::vector<double>>& dashes) {
    const Dashes d{offset, dashes.value_or(std::vector<double>{})};
    if (linedash_ == d) return;
    out_ += d.second.empty() ? "[] 0 setdash\n" : "[" + numsToStr(d.second) + "] " + num(offset) + " setdash\n";
    linedash_ = d;
}

std::string RendererPs::convertPath(const svg::PathData& path, const svg::Affine& transform, bool clip, bool simplify) {
    std::optional<std::array<double, 4>> box;
    if (clip) box = std::array<double, 4>{0.0, 0.0, width_ * 72.0, height_ * 72.0};
    return pdf::pathOperations(path, transform, box, simplify, std::nullopt, &error, "cl");
}

std::string RendererPs::clipCmd(const pdf::DrawGc& gc) {
    std::string clip;
    if (gc.state.cliprect) {
        const auto& r = *gc.state.cliprect;
        clip += numsToStr({r[0], r[1], r[2] - r[0], r[3] - r[1]}) + " rectclip\n";
    }
    if (gc.state.clippath) {
        // matplotlib names the procedures by the path and its transform (by identity: one of each for an Axes)
        const auto& p = *gc.state.clippath;
        const auto& t = gc.state.clipTransform;
        const Clip key{p.vertices ? *p.vertices : std::vector<double>{}, p.codes ? *p.codes : std::vector<unsigned char>{},
                       {t.sx, t.shx, t.tx, t.shy, t.sy, t.ty}};
        const auto known = std::find(clips_.begin(), clips_.end(), key);
        const std::string name = "c" + std::to_string(known - clips_.begin());
        if (known == clips_.end()) {
            out_ += "/" + name + " {\n" + convertPath(p, t, false, false) + "\nclip\nnewpath\n} bind def\n";
            clips_.push_back(key);
        }
        clip += name + "\n";
    }
    return clip;
}

std::string RendererPs::createHatch(const std::string& hatch, double linewidth, const svg::PathData& path) {
    const auto known = std::find(hatches_.begin(), hatches_.end(), hatch);
    const std::string name = "H" + std::to_string(known - hatches_.begin());
    if (known != hatches_.end()) return name;
    svg::Affine scale;
    scale.sx = scale.sy = 72;
    out_ += "  << /PatternType 1\n     /PaintType 2\n     /TilingType 2\n     /BBox[0 0 72 72]\n     /XStep 72\n"
            "     /YStep 72\n\n     /PaintProc {\n        pop\n        " +
            general(linewidth) + " setlinewidth\n" + convertPath(path, scale, false, false) +
            "\n        gsave\n        fill\n        grestore\n        stroke\n     } bind\n   >>\n   matrix\n   0 " +
            general(height_ * 72) + " translate\n   makepattern\n   /" + name + " exch def\n";
    hatches_.push_back(hatch);
    return name;
}

// --- The drawing calls ------------------------------------------------------------------------------

void RendererPs::drawPs(const std::string& ps, const pdf::DrawGc& gc, const std::optional<std::vector<double>>& rgbFace,
                        bool fill, bool stroke) {
    const auto& s = gc.state;
    const auto rgb = gc.rgbIsNone ? std::nullopt : std::optional(s.rgb);
    const bool mightStroke = s.linewidth > 0 && !isTransparent(rgb);
    stroke = stroke && mightStroke;
    fill = fill && !isTransparent(rgbFace);
    const bool hatch = s.hatch && !s.hatch->empty();
    if (mightStroke) {
        setLinewidth(s.linewidth);
        setLinejoin(s.joinstyle);
        setLinecap(s.capstyle);
        setLinedash(s.dashOffset, s.dashes);
    }
    if (mightStroke || hatch) {
        if (!rgb) {
            if (error.empty()) error = "a hatch without a colour in its graphics context";
            return;
        }
        setColor(*rgb);
    }
    out_ += "gsave\n";
    const std::string clip = clipCmd(gc);
    out_ += clip;
    out_ += strip(ps) + "\n";
    if (fill) {
        if (stroke || hatch) out_ += "gsave\n";
        setColor(*rgbFace, false);
        out_ += "fill\n";
        if (stroke || hatch) out_ += "grestore\n";
    }
    if (hatch) {
        const std::string name = createHatch(*s.hatch, s.hatchLinewidth, s.hatchPath);
        const auto& c = s.hatchColor ? *s.hatchColor : s.rgb;
        out_ += "gsave\n" + numsToStr({c[0], c[1], c[2]}) + " " + name + " setpattern fill grestore\n";
    }
    if (stroke) out_ += "stroke\n";
    out_ += "grestore\n";
}

void RendererPs::drawPath(pdf::DrawGc& gc, const svg::PathData& path, const svg::Affine& transform,
                          const std::optional<std::vector<double>>& rgbFace) {
    const bool clip = !rgbFace && !gc.hasHatchPath;
    drawPs(convertPath(path, transform, clip, path.simplify && clip), gc, rgbFace);
}

void RendererPs::drawMarkers(pdf::DrawGc& gc, const svg::PathData& markerPath, const svg::Affine& markerTrans,
                             const svg::PathData& path, const svg::Affine& trans,
                             const std::optional<std::vector<double>>& rgbFace) {
    const auto& s = gc.state;
    const double alpha = s.forcedAlpha || s.rgb.size() == 3 ? s.alpha : s.rgb[3];
    const bool stroke = s.linewidth > 0 && alpha > 0;
    std::string ps = "/o {\ngsave\nnewpath\ntranslate\n";
    if (stroke)
        ps += support::fixed(s.linewidth, 1) + " setlinewidth\n" + linejoinCmd(s.joinstyle) + "\n" + linecapCmd(s.capstyle) + "\n";
    ps += convertPath(markerPath, markerTrans, false, false) + "\n";
    if (rgbFace) {
        if (stroke) ps += "gsave\n";
        if (!isTransparent(rgbFace)) ps += colorCmd(*rgbFace) + "\nfill\n";
        if (stroke) ps += "grestore\n";
    }
    if (stroke) ps += "stroke\n";
    ps += "grestore\n} bind def";
    for (const auto& [x, y] : pdf::segmentEnds(path, trans, std::array<double, 4>{0, 0, width_ * 72, height_ * 72}))
        ps += "\n" + general(x) + " " + general(y) + " o";
    drawPs(ps, gc, rgbFace, false, false);
}

void RendererPs::drawPathCollection(const pdf::DrawGc& gc, const svg::RendererSVG::Collection& c) {
    // A path in line costs (len_path + 2) * uses_per_path; a procedure len_path + 3 and 3 for each use.
    const std::size_t lenPath = c.paths.empty() ? 0 : c.paths[0].size(), uses = pdf::usesPerPath(c);
    const bool optimize = lenPath + 3 * uses + 3 < (lenPath + 2) * uses;
    const auto rawPaths = pdf::rawCollectionPaths(c);
    const std::string prefix = "p" + std::to_string(collections_) + "_";
    if (optimize) {
        for (std::size_t i = 0; i < rawPaths.size(); ++i)
            out_ += "/" + prefix + std::to_string(i) + " {\nnewpath\ntranslate\n" +
                    convertPath(rawPaths[i].first, rawPaths[i].second, false, false) + "\n} bind def\n";
        ++collections_;
    }
    pdf::iterCollection(gc, c, rawPaths.size(), &error,
                        [&](std::size_t id, double xo, double yo, pdf::DrawGc& gc0, const std::optional<std::vector<double>>& fc) {
                            if (optimize) {
                                drawPs(general(xo) + " " + general(yo) + " " + prefix + std::to_string(id), gc0, fc);
                                return;
                            }
                            svg::Affine t = rawPaths[id].second;
                            if (xo != 0 || yo != 0) t.tx += xo, t.ty += yo;  // transform.frozen().translate(xo, yo)
                            drawPath(gc0, rawPaths[id].first, t, fc);
                        });
}

void RendererPs::drawImage(pdf::DrawGc& gc, double x, double y, int width, int height,
                           const std::vector<unsigned char>& rgba, const std::optional<svg::Affine>& transform) {
    std::string data;  // the RGB values, from the last row to the first
    data.reserve(std::size_t(width) * std::size_t(height) * 3);
    for (int row = height - 1; row >= 0; --row)
        for (int col = 0; col < width; ++col)
            for (int k = 0; k < 3; ++k)
                data.push_back(char(rgba[(std::size_t(row) * std::size_t(width) + std::size_t(col)) * 4 + std::size_t(k)]));
    std::string matrix = "1 0 0 1 0 0";
    const double magnification = imageDpi_ / 72;
    double xscale = width / magnification, yscale = height / magnification;
    if (transform) {
        const auto& t = *transform;
        matrix.clear();
        for (const double v : {t.sx, t.shy, t.shx, t.sy, t.tx, t.ty}) matrix += (matrix.empty() ? "" : " ") + support::pythonRepr(v);
        xscale = yscale = 1;
    }
    const std::string clip = clipCmd(gc), w = std::to_string(width), h = std::to_string(height);
    out_ += "gsave\n" + clip + "\n" + general(x) + " " + general(y) + " translate\n[" + matrix + "] concat\n" + general(xscale) +
            " " + general(yscale) + " scale\n/DataString " + w + " string def\n" + w + " " + h + " 8 [ " + w + " 0 0 -" + h +
            " 0 " + h + " ]\n{\ncurrentfile DataString readhexstring pop\n} bind false 3 colorimage\n";
    out_ += hexLines(data);
    out_ += "\ngrestore\n";
}

void RendererPs::drawGouraudTriangles(pdf::DrawGc&, const std::vector<std::array<std::array<double, 2>, 3>>& points,
                                      const std::vector<std::array<std::array<double, 4>, 3>>& colors,
                                      const svg::Affine& trans) {
    if (points.empty()) return;
    std::vector<std::array<double, 2>> flat;
    for (const auto& tri : points)
        for (const auto& p : tri) {
            const auto q = svg::applyAffine(trans, p[0], p[1]);
            flat.push_back({q[0], q[1]});
        }
    // the points mapped onto 32-bit integers between their bounds, widened by 4096
    double pmin[2], pmax[2], factor[2];
    for (std::size_t k = 0; k < 2; ++k) {
        pmin[k] = pmax[k] = flat[0][k];
        for (const auto& p : flat) {
            if (!std::isfinite(p[k])) {
                if (error.empty()) error = "a Gouraud shading with a point that is not finite";
                return;
            }
            pmin[k] = std::min(pmin[k], p[k]), pmax[k] = std::max(pmax[k], p[k]);
        }
        pmin[k] -= 1 << 12, pmax[k] += 1 << 12;
        factor[k] = std::ceil(double(0xffffffffu) / (pmax[k] - pmin[k]));
    }
    std::string data;  // a flag byte, x and y as big-endian u4, the colour as u1 (NumPy's casts: truncation)
    for (std::size_t i = 0; i < flat.size(); ++i) {
        data.push_back('\0');
        for (std::size_t k = 0; k < 2; ++k) {
            const auto u = static_cast<std::uint32_t>(static_cast<std::uint64_t>((flat[i][k] - pmin[k]) * factor[k]));
            for (int shift = 24; shift >= 0; shift -= 8) data.push_back(static_cast<char>((u >> shift) & 0xff));
        }
        for (std::size_t k = 0; k < 3; ++k)
            data.push_back(static_cast<char>(static_cast<unsigned char>(colors[i / 3][i % 3][k] * 255.0)));
    }
    out_ += "gsave\n<< /ShadingType 4\n   /ColorSpace [/DeviceRGB]\n   /BitsPerCoordinate 32\n   /BitsPerComponent 8\n"
            "   /BitsPerFlag 8\n   /AntiAlias true\n   /Decode [ " +
            general(pmin[0]) + " " + general(pmax[0]) + " " + general(pmin[1]) + " " + general(pmax[1]) +
            " 0 1 0 1 0 1 ]\n   /DataSource <\n" + hexLines(data) + "\n>\n>>\nshfill\ngrestore\n";
}

// --- Text -------------------------------------------------------------------------------------------

// The PostScript name of a font (`ascii`: as text names it, other characters as question marks)
std::string RendererPs::fontName(const std::string& file, bool ascii) {
    FT2Font* font = fonts_.get({file});
    if (!font) {
        if (error.empty()) error = fonts_.error;
        return {};
    }
    const char* postscriptName = FT_Get_Postscript_Name(font->get_face());
    std::string name = postscriptName ? postscriptName : "UNAVAILABLE";
    if (ascii)
        for (char& c : name)
            if (static_cast<unsigned char>(c) >= 0x80) c = '?';
    return name;
}

void RendererPs::drawText(pdf::DrawGc& gc, double x, double y, const std::string& s, const std::vector<std::string>& fonts,
                          double size, double angle, const std::optional<std::vector<std::string>>& features,
                          const std::optional<text::Language>& language) {
    if (isTransparent(gc.rgbIsNone ? std::nullopt : std::optional(gc.state.rgb))) return;
    const auto items = text::layoutItems(fonts_, fonts, s, size, 72, FT_LOAD_NO_HINTING, features, language, error, locale_);
    if (!error.empty()) return;
    std::vector<std::pair<std::string, std::string>> groups;  // the runs of one font: its name, its glyphs
    for (const auto& item : items) {
        const std::string file = fonts_.nameOf(item.ft_object);
        const int subset = characterTracker_.trackGlyph(file, item.character, unsigned(item.glyph_index)).subset;
        const std::string name = fontName(file, true) + "-" + std::to_string(subset);
        if (groups.empty() || groups.back().first != name) groups.emplace_back(name, "");
        groups.back().second += general(item.x) + " " + general(item.y) + " m /" +
                                item.ft_object->get_glyph_name(unsigned(item.glyph_index)) + " glyphshow\n";
    }
    setColor(gc.state.rgb);
    for (const auto& [name, glyphs] : groups) {
        out_ += "/" + name + " " + support::fixed(size, 3) + " selectfont\n";
        const std::string clip = clipCmd(gc);
        out_ += "gsave\n" + clip + "\n" + general(x) + " " + general(y) + " translate\n" + general(angle) + " rotate\n" + glyphs +
                "grestore\n";
    }
}

void RendererPs::drawMathtext(pdf::DrawGc& gc, double x, double y, double angle, const std::vector<MathGlyph>& glyphs,
                              const std::vector<std::array<double, 4>>& rects) {
    if (isTransparent(gc.rgbIsNone ? std::nullopt : std::optional(gc.state.rgb))) return;
    setColor(gc.state.rgb);
    out_ += "gsave\n" + general(x) + " " + general(y) + " translate\n" + general(angle) + " rotate\n";
    std::string last;
    for (const auto& g : glyphs) {
        const int subset = characterTracker_.trackGlyph(g.file, std::u32string(1, g.character), g.index).subset;
        const std::string font = "/" + fontName(g.file, false) + "-" + std::to_string(subset) + " " + support::pythonRepr(g.size);
        FT2Font* face = fonts_.get({g.file});
        if (!face) return;  // (fontName has given the error)
        if (font != last) out_ += font + " selectfont\n";
        last = font;
        out_ += general(g.ox) + " " + general(g.oy) + " moveto\n/" + face->get_glyph_name(g.index) + " glyphshow\n";
    }
    for (const auto& r : rects) {
        for (const double v : r) out_ += support::pythonRepr(v) + " ";
        out_ += "rectfill\n";
    }
    out_ += "grestore\n";
}

// _font_to_ps_type3: the glyphs of one subset as a Type 3 font
std::string RendererPs::type3Font(const std::string& file, int subset) {
    FT2Font* font = fonts_.get({file});
    if (!font) {
        if (error.empty()) error = fonts_.error;
        return {};
    }
    const FT_Face face = font->get_face();
    const std::string inverse = support::pythonRepr(1 / double(face->units_per_EM));
    const auto& glyphs = characterTracker_.used(file, subset);
    std::string encoding, entries;
    for (const auto& [code, glyph] : glyphs) {
        const std::string name = font->get_glyph_name(glyph);
        encoding += (encoding.empty() ? "/" : " /") + name;
        font->load_glyph(glyph, FT_LOAD_NO_SCALE);
        if (!font->error.empty()) {
            if (error.empty()) error = file + ": " + font->error;
            return {};
        }
        FT_BBox box;
        FT_Glyph_Get_CBox(font->get_glyphs().back(), FT_GLYPH_BBOX_SUBPIXELS, &box);
        entries += "/" + name + "{" + std::to_string(face->glyph->metrics.horiAdvance) + " 0 " + std::to_string(box.xMin) + " " +
                   std::to_string(box.yMin) + " " + std::to_string(box.xMax) + " " + std::to_string(box.yMax) + " sc\n";
        auto vertices = std::make_shared<std::vector<double>>();
        auto codes = std::make_shared<std::vector<unsigned char>>();
        font->get_path(*vertices, *codes);
        for (double& v : *vertices) v *= 64;  // back to TrueType's units
        mpl::PathIterator path(vertices, codes, false, 0.0);
        agg::trans_affine identity;
        agg::rect_d noClip(0.0, 0.0, 0.0, 0.0);
        // no code for quadratic curves (they become cubic ones), none for the closing (each contour ends where it began)
        static const std::array<std::string, 5> operators{"m", "l", "", "c", ""};
        if (!convert_to_string(path, identity, noClip, false, SketchParams{0.0, 0.0, 0.0}, 0, operators, true, entries) &&
            error.empty())
            error = "Malformed path codes";
        entries += "ce} _d\n";
    }
    font->clear();
    const auto& b = face->bbox;
    return "%!PS-Adobe-3.0 Resource-Font\n%%Creator: Converted from TrueType to Type 3 by Matplotlib.\n10 dict begin\n"
           "/FontName /" + fontName(file, false) + "-" + std::to_string(subset) + " def\n/PaintType 0 def\n/FontMatrix [" + inverse +
           " 0 0 " + inverse + " 0 0] def\n/FontBBox [" + std::to_string(b.xMin) + " " + std::to_string(b.yMin) + " " +
           std::to_string(b.xMax) + " " + std::to_string(b.yMax) + "] def\n/FontType 3 def\n/Encoding [" + encoding +
           "] def\n/CharStrings " + std::to_string(glyphs.size() + 1) + " dict dup begin\n/.notdef 0 def\n" + entries +
           "end readonly def\n\n/BuildGlyph {\n exch begin\n CharStrings exch\n 2 copy known not {pop /.notdef} if\n"
           " true 3 1 roll get exec\n end\n} _d\n\n/BuildChar {\n 1 index /Encoding get exch get\n"
           " 1 index /BuildGlyph get exec\n} _d\n\nFontName currentdict end definefont pop\n";
}

// _font_to_ps_type42: the glyphs of one subset as a Type 42 font, the font's own TrueType outlines. (The subset is
// trueTypeSubset's, which keeps the glyphs' numbers; matplotlib's is fontTools', with a larger set of tables.)
std::string RendererPs::type42Font(const std::string& file, int subset) {
    FT2Font* font = fonts_.get({file});
    if (!font) {
        if (error.empty()) error = fonts_.error;
        return {};
    }
    const FT_Face face = font->get_face();
    std::vector<unsigned> glyphs;
    for (const auto& used : characterTracker_.used(file, subset)) glyphs.push_back(used.second);
    std::sort(glyphs.begin(), glyphs.end());
    glyphs.erase(std::unique(glyphs.begin(), glyphs.end()), glyphs.end());
    const auto font42 = text::trueTypeSubset(face, glyphs);
    if (font42.data.empty()) {
        if (error.empty()) error = file + ": a Type 42 font needs TrueType outlines";
        return {};
    }
    std::string chars;
    std::size_t defined = 1;
    for (const unsigned glyph : glyphs) {
        if (glyph == 0) continue;
        chars += "/" + font->get_glyph_name(glyph) + " " + std::to_string(glyph) + " def\n";
        ++defined;
    }
    // strings of less than 65536 bytes, cut where a table or a glyph begins, each with a zero after it
    std::string sfnts = "/sfnts[";
    const auto& cuts = font42.breakpoints;
    for (std::size_t at = 0; at < font42.data.size();) {
        std::size_t next = *(std::lower_bound(cuts.begin(), cuts.end(), at + 65534) - 1);
        if (next <= at) next = cuts.back();  // (a longer string has to do)
        std::string hex = hexLines(font42.data.substr(at, next - at));
        hex.erase(std::remove(hex.begin(), hex.end(), '\n'), hex.end());
        sfnts += "<" + hex + "00>";
        at = next;
    }
    sfnts += "]def";
    std::string lines;
    for (std::size_t i = 0; i < sfnts.size(); i += 100) lines += sfnts.substr(i, 100) + "\n";

    // the names of the font's name table that say `id`, as text of a PostScript string
    const auto named = [&](unsigned id) {
        std::string out;
        for (FT_UInt i = 0; i < FT_Get_Sfnt_Name_Count(face) && out.empty(); ++i) {
            FT_SfntName name;
            if (FT_Get_Sfnt_Name(face, i, &name) || name.name_id != id) continue;
            const bool wide = name.platform_id != 1;  // UTF-16, big-endian
            for (FT_UInt k = 0; k + (wide ? 1 : 0) < name.string_len; k += wide ? 2 : 1) {
                const unsigned c = wide ? unsigned(name.string[k]) << 8 | name.string[k + 1] : name.string[k];
                if (c == '(' || c == ')' || c == '\\') out += '\\';
                out += c >= 0x20 && c < 0x7f ? char(c) : '?';
            }
        }
        return out;
    };
    const auto* head = static_cast<const TT_Header*>(FT_Get_Sfnt_Table(face, FT_SFNT_HEAD));
    const auto* post = static_cast<const TT_Postscript*>(FT_Get_Sfnt_Table(face, FT_SFNT_POST));
    const double em = double(face->units_per_EM);
    const auto& b = face->bbox;
    return "%!PS-TrueTypeFont-1.0-" + support::fixed(head ? double(head->Font_Revision) / 65536 : 0.0, 7) +
           "\n10 dict begin\n/FontType 42 def\n/FontMatrix [1 0 0 1 0 0] def\n/FontName /" + fontName(file, false) + "-" +
           std::to_string(subset) + " def\n/FontInfo 7 dict dup begin\n/FullName (" + named(4) + ") def\n/FamilyName (" + named(1) +
           ") def\n/Version (" + named(5) + ") def\n/ItalicAngle " +
           support::pythonRepr(post ? double(post->italicAngle) / 65536 : 0.0) + " def\n/isFixedPitch " +
           (post && post->isFixedPitch ? "true" : "false") + " def\n/UnderlinePosition " +
           std::to_string(post ? post->underlinePosition : 0) + " def\n/UnderlineThickness " +
           std::to_string(post ? post->underlineThickness : 0) +
           " def\nend readonly def\n/Encoding StandardEncoding def\n/FontBBox [" +
           numsToStr({double(b.xMin) / em, double(b.yMin) / em, double(b.xMax) / em, double(b.yMax) / em}) +
           "] def\n/PaintType 0 def\n/CIDMap 0 def\n/CharStrings " + std::to_string(defined) +
           " dict dup begin\n/.notdef 0 def\n" + chars + "end readonly def\n" + lines +
           "FontName currentdict end definefont pop\n";
}

// --- The file ---------------------------------------------------------------------------------------

std::string RendererPs::file(const FileOptions& options) {
    double paperWidth = width_, paperHeight = height_;
    if (!options.eps && options.paper != "figure") {
        const auto paper = std::find_if(std::begin(kPapers), std::end(kPapers), [&](const Paper& p) { return options.paper == p.name; });
        if (paper == std::end(kPapers)) {
            if (error.empty()) error = "'" + options.paper + "' is not a paper size";
            return {};
        }
        paperWidth = paper->width, paperHeight = paper->height;
        if (options.landscape) std::swap(paperWidth, paperHeight);
    }
    // the figure in the middle of the paper
    double xo = 72 * 0.5 * (paperWidth - width_), yo = 72 * 0.5 * (paperHeight - height_);
    double llx = xo, lly = yo, urx = llx + width_ * 72, ury = lly + height_ * 72;
    if (options.landscape) {
        std::swap(llx, lly), std::swap(urx, ury);
        const double x = xo;
        xo = 72 * paperHeight - yo, yo = x;
    }
    std::string f = options.eps ? "%!PS-Adobe-3.0 EPSF-3.0\n" : "%!PS-Adobe-3.0\n";
    if (!options.eps) {
        if (options.paper != "figure") f += "%%DocumentPaperSizes: " + options.paper + "\n";
        f += "%%Pages: 1\n";
    }
    f += "%%LanguageLevel: 3\n";
    if (options.title) f += "%%Title: " + *options.title + "\n";
    f += "%%Creator: " + options.creator + "\n";
    if (options.date) f += "%%CreationDate: " + *options.date + "\n";
    f += std::string("%%Orientation: ") + (options.landscape ? "landscape" : "portrait") + "\n";
    f += "%%BoundingBox: " + std::to_string(static_cast<long long>(llx)) + " " + std::to_string(static_cast<long long>(lly)) + " " +
         std::to_string(static_cast<long long>(std::ceil(urx))) + " " + std::to_string(static_cast<long long>(std::ceil(ury))) + "\n";
    f += "%%HiResBoundingBox: " + support::fixed(llx, 6) + " " + support::fixed(lly, 6) + " " + support::fixed(urx, 6) + " " +
         support::fixed(ury, 6) + "\n%%EndComments\n%%BeginProlog\n";
    std::string fonts;
    std::size_t entries = std::size(kDefinitions);
    for (const std::string& file : characterTracker_.files()) {
        const int subsets = characterTracker_.subsets(file);
        entries += std::size_t(subsets);
        for (int k = 0; k < subsets; ++k)
            if (!characterTracker_.used(file, k).empty()) fonts += fonttype_ == 42 ? type42Font(file, k) : type3Font(file, k);
    }
    f += "/mpldict " + std::to_string(entries) + " dict def\nmpldict begin\n";
    for (const char* definition : kDefinitions) f += std::string(definition) + "\n";
    f += fonts + "end\n%%EndProlog\n";
    if (!options.eps) f += "%%Page: 1 1\n";
    f += "mpldict begin\n" + numsToStr({xo, yo}) + " translate\n";
    if (options.landscape) f += "90 rotate\n";
    f += "0 0 " + numsToStr({width_ * 72, height_ * 72}) + " rectclip\n" + out_ + "\nend\nshowpage\n";
    if (!options.eps) f += "%%EOF\n";
    return f;
}

}  // namespace calculate_plot::ps
