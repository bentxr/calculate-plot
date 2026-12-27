// Derived from Matplotlib 3.11.2: lib/matplotlib/backends/backend_ps.py (_nums_to_str, _font_to_ps_type3, _serialize_type42,
// _generate_sfnts, RendererPS,
// FigureCanvasPS._print_figure, _get_bbox_header, _psDefs, papersize).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "pdf/pdf_file.h"  // DrawGc: the graphics context of the calls, and the pieces both writers use

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::ps {

// _nums_to_str: three decimals, without trailing zeros, separated by blanks
std::string numsToStr(const std::vector<double>& numbers);

struct FileOptions {
    bool eps = false;
    int fonttype = 3;              // rcParams["ps.fonttype"]
    std::string paper = "letter";  // rcParams["ps.papersize"]: a name of the list of papers, or "figure"
    bool landscape = false;
    std::optional<std::string> title;  // %%Title: the file's name
    std::string creator = "calculate-plot";
    std::optional<std::string> date;  // %%CreationDate; none is written without it
};

class RendererPs {
public:
    // `width`, `height`: the figure's, in inches; `imageDpi`: what its images are drawn at
    // `fonttype`: how the fonts are embedded, 3 or 42 (rcParams["ps.fonttype"])
    RendererPs(double width, double height, double imageDpi, text::FontCache& fonts, std::string locale, int fonttype = 3);
    void drawPath(pdf::DrawGc& gc, const svg::PathData& path, const svg::Affine& transform,
                  const std::optional<std::vector<double>>& rgbFace);
    void drawMarkers(pdf::DrawGc& gc, const svg::PathData& markerPath, const svg::Affine& markerTrans,
                     const svg::PathData& path, const svg::Affine& trans,
                     const std::optional<std::vector<double>>& rgbFace);
    void drawPathCollection(const pdf::DrawGc& gc, const svg::RendererSVG::Collection& c);
    void drawImage(pdf::DrawGc& gc, double x, double y, int width, int height, const std::vector<unsigned char>& rgba,
                   const std::optional<svg::Affine>& transform);
    void drawGouraudTriangles(pdf::DrawGc& gc, const std::vector<std::array<std::array<double, 2>, 3>>& points,
                              const std::vector<std::array<std::array<double, 4>, 3>>& colors, const svg::Affine& trans);
    void drawText(pdf::DrawGc& gc, double x, double y, const std::string& s, const std::vector<std::string>& fonts,
                  double size, double angle, const std::optional<std::vector<std::string>>& features,
                  const std::optional<text::Language>& language);
    using MathGlyph = pdf::RendererPdf::MathGlyph;
    void drawMathtext(pdf::DrawGc& gc, double x, double y, double angle, const std::vector<MathGlyph>& glyphs,
                      const std::vector<std::array<double, 4>>& rects);
    // The whole file: header, prolog with the fonts used, the page
    std::string file(const FileOptions& options);
    std::string error;

private:
    using Color = std::array<double, 3>;
    using Dashes = std::pair<double, std::vector<double>>;
    void setColor(const std::vector<double>& rgb, bool store = true);
    void setLinewidth(double linewidth);
    void setLinejoin(const std::string& joinstyle);
    void setLinecap(const std::string& capstyle);
    void setLinedash(double offset, const std::optional<std::vector<double>>& dashes);
    std::string convertPath(const svg::PathData& path, const svg::Affine& transform, bool clip, bool simplify);
    std::string clipCmd(const pdf::DrawGc& gc);  // (defines the clip path's procedure on its first use)
    std::string createHatch(const std::string& hatch, double linewidth, const svg::PathData& path);
    void drawPs(const std::string& ps, const pdf::DrawGc& gc, const std::optional<std::vector<double>>& rgbFace,
                bool fill = true, bool stroke = true);
    std::string fontName(const std::string& file, bool ascii);
    std::string type3Font(const std::string& file, int subset);
    std::string type42Font(const std::string& file, int subset);

    double width_, height_, imageDpi_;
    text::FontCache& fonts_;
    std::string locale_;
    std::string out_;
    // the state the page is in (none at first)
    std::optional<Color> color_;
    std::optional<double> linewidth_;
    std::optional<std::string> linejoin_, linecap_;
    std::optional<Dashes> linedash_;
    std::vector<std::string> hatches_;
    struct Clip {
        std::vector<double> vertices;
        std::vector<unsigned char> codes;
        std::array<double, 6> transform;
        bool operator==(const Clip& o) const {
            return vertices == o.vertices && codes == o.codes && transform == o.transform;
        }
    };
    std::vector<Clip> clips_;
    int collections_ = 0;
    int fonttype_;
    pdf::CharacterTracker characterTracker_;
};

}  // namespace calculate_plot::ps
