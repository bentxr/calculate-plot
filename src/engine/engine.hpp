#pragma once

#include "engine/navigation.hpp"
#include "model/figure_model.hpp"
#include "text/text_render.h"

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

struct AggDrawing {
    std::string trace;  // the draw calls, in the trace format of tools/oracle/record.py
    std::string error;  // empty when every call of the figure file was understood
};

struct DrawOptions {
    std::string fontDirectory;                    // where matplotlib's bundled fonts are
    std::string locale = text::kReferenceLocale;  // the shaping language of texts that set none
};

// Runs a figure file's calls, and the size savefig would give the figure, in pixels; {0, 0} and why not in *error
std::array<double, 2> savedSize(const model::Figure& figure, const DrawOptions& options, std::string* error);

// Runs a figure file's calls and draws the figure as matplotlib's FigureCanvasAgg.draw would.
AggDrawing drawAgg(const model::Figure& figure, const DrawOptions& options);

// Runs a figure file's calls and draws the figure on a screen of `ratio` device pixels per logical
// pixel, as matplotlib's Qt canvas does (drawScreenTrace).
// With a canvas of `size` logical pixels, the figure is first resized to it as FigureCanvasQT.resizeEvent does.
AggDrawing drawScreen(const model::Figure& figure, double ratio, const DrawOptions& options,
                      std::optional<std::array<double, 2>> size = std::nullopt);

// A gesture of the navigation toolbar on the figure drawn on a screen of `ratio` device pixels per logical pixel in
// a canvas of `size` logical pixels: the set_xlim / set_ylim calls it makes, by the names the file gives the Axes
// (none: the toolbar does nothing).
struct NavigationResult {
    std::vector<model::Call> calls;
    std::string error;
};

// The toolbar's text for the pointer at each point (logical pixels) of the figure on that screen and canvas.
struct PointerTexts {
    std::vector<std::string> texts;
    std::string error;
};

// What contains a point of the figure on that screen and canvas (Artist.contains of the lines, collections, patches and
// images of every Axes): the Axes and the child by their order, and the indices matplotlib gives.
struct Contained {
    std::size_t axes = 0, child = 0;
    std::vector<int> indices;
};
struct ContainedAt {
    std::vector<std::vector<Contained>> points;
    std::string error;
};
ContainedAt contained(const model::Figure& figure, double ratio, std::array<double, 2> size, const std::vector<std::array<double, 2>>& points,
                      const DrawOptions& options);

// Points of the canvas, as pointerTexts takes them, in the data of the Axes that a call (by number) draws in.
struct DataPoints {
    bool found = false;  // the call draws in one
    bool polar = false;
    std::vector<std::array<double, 2>> at;
    std::string error;
};

// Path(corners).contains_points: which points are inside; one that is not finite is not.
std::vector<bool> pointsInRegion(const std::vector<std::pair<double, double>>& corners, const std::vector<double>& x, const std::vector<double>& y);

// The topmost layer under a point, in the topmost Axes there: the number of its call in the file; the index, the nearest one, of
// the point, marker, bar or cell under it (those of an image or a mesh row by row), and how many of them the layer has.
struct Picked {
    bool any = false;
    std::size_t call = 0;
    std::optional<std::size_t> index;
    std::size_t count = 0;
    std::string error;
};
// Where the items of the layers of some calls (by number) are, in logical pixels from the top-left; NaN outside the view of their
// Axes. A layer for each of a call's lines, or for the first thing it draws that has `count` items.
struct LayerItems {
    std::size_t call = 0;
    std::string axes;  // its name in the file
    std::vector<std::array<double, 2>> at;
};
struct LayersItems {
    std::vector<LayerItems> layers;
    std::string error;
};

// A figure on a screen, as drawScreen draws it, kept to be asked: each question may be asked many times, and
// none changes it. One thread at a time.
class Drawn {
public:
    Drawn(std::shared_ptr<const model::Figure> figure, double ratio, std::array<double, 2> size, const DrawOptions& options);
    ~Drawn();
    Drawn(const Drawn&) = delete;
    Drawn& operator=(const Drawn&) = delete;

    const std::string& error() const;  // why it could not be drawn: then no question may be asked
    std::string takeTrace();           // of its drawing, once
    NavigationResult navigate(const NavigationGesture& gesture) const;
    PointerTexts pointerTexts(const std::vector<std::array<double, 2>>& points) const;
    DataPoints dataPoints(std::size_t call, const std::vector<std::array<double, 2>>& points) const;
    LayersItems layerItems(const std::map<std::size_t, std::size_t>& counts) const;
    Picked pick(std::array<double, 2> point) const;

private:
    struct Kept;
    std::unique_ptr<Kept> kept_;
};

// The names the figure file gives the figure's Axes, in Figure.axes' order ("" for an unnamed one).
std::vector<std::string> axesNames(const model::Figure& figure, const DrawOptions& options, std::string* error);

// Runs a figure file's calls without drawing the figure: what they refuse, or "".
std::string runCalls(const model::Figure& figure, const DrawOptions& options);

struct SvgDrawing {
    std::string trace;  // the draw calls, in the trace format of record.py's record_svg
    std::string error;
};

// The SVG metadata calculate-plot writes unless told otherwise: no date, so that the same figure
// gives the same bytes.
inline const std::vector<std::pair<std::string, std::optional<std::string>>> kSvgMetadata = {
    {"Creator", "calculate-plot"}, {"Date", std::nullopt}};
// The hash salt of the SVG ids when rcParams["svg.hashsalt"] is None (matplotlib then uses a
// random one, so its SVG bytes change from run to run).
inline const char* const kSvgHashSalt = "calculate-plot";

// Runs a figure file's calls and draws the figure as matplotlib's FigureCanvasSVG.print_svg would.
SvgDrawing drawSvg(const model::Figure& figure, const DrawOptions& options);

struct PdfDrawing {
    std::string trace;  // the draw calls, in the trace format of record.py's record_pdf
    std::string paper;  // for a PostScript file: rcParams["ps.papersize"]
    bool landscape = false;  // savefig's orientation
    int fonttype = 3;        // and rcParams["ps.fonttype"]
    std::string error;
};

// The PDF metadata calculate-plot writes: no date, so that the same figure gives the same bytes.
inline const std::vector<std::pair<std::string, std::optional<std::string>>> kPdfMetadata = {
    {"Creator", "calculate-plot"}, {"Producer", "calculate-plot"}, {"CreationDate", std::nullopt}};

// Runs a figure file's calls and draws the figure as matplotlib's FigureCanvasPdf.print_pdf would.
PdfDrawing drawPdf(const model::Figure& figure, const DrawOptions& options);

// The same for a PostScript or EPS file (FigureCanvasPS.print_ps, print_eps): its renderer is given the same calls.
PdfDrawing drawPs(const model::Figure& figure, const DrawOptions& options);

}  // namespace calculate_plot::engine
