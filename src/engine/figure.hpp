// Derived from Matplotlib 3.11.2: lib/matplotlib/figure.py (Figure, SubFigure), lib/matplotlib/backend_bases.py
// (FigureCanvasBase.print_figure, get_width_height), lib/matplotlib/_tight_bbox.py (adjust_bbox) and
// lib/matplotlib/backends/backend_agg.py (FigureCanvasAgg.draw).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/axes_kind.hpp"
#include "engine/constrained_layout.hpp"
#include "engine/tight_layout.hpp"

#include "engine/artist.hpp"
#include "engine/gridspec.hpp"
#include "engine/trace_renderer.hpp"
#include "rc/rc_params.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace calculate_plot::engine {

struct FigureOptions {
    std::optional<std::array<double, 2>> figsize;
    std::optional<double> dpi;
    std::optional<colors::Spec> facecolor, edgecolor;
    double linewidth = 0.0;
    std::optional<bool> frameon;
};

class Axes;

// The figure's layout engine (Figure.set_layout_engine): constrained (or compressed), tight, or the
// placeholder that fig.tight_layout() and layout='none' leave
struct LayoutEngine {
    enum class Kind { Constrained, Tight, Placeholder } kind = Kind::Placeholder;
    ConstrainedLayoutParams constrained;
    TightLayoutOptions tight;
    bool adjustCompatible = true;  // subplots_adjust is taken (not with the constrained layout)
};

// The options of a SubFigure (facecolor 'none', edgecolor rcParams figure.edgecolor, linewidth 0, frameon
// rcParams figure.frameon when not given)
struct SubfigureOptions {
    std::optional<colors::Spec> facecolor, edgecolor;
    double linewidth = 0.0;
    std::optional<bool> frameon;
};

class Figure : public Artist {
public:
    Figure(const rc::Params& rc, const FigureOptions& options);
    // SubFigure(parent, subplotspec, ...): a figure in cells of a grid of its parent (a figure or a
    // subfigure). It shares the root's dpi, transFigure and subplot parameters; its box is its share of the
    // parent's (bbox_relative through the parent's transSubfigure).
    Figure(Figure& parent, const SubplotSpec& spec, const SubfigureOptions& options);
    ~Figure() override;
    void draw(Renderer& renderer) override;
    void setDpi(double value);  // Figure.dpi = value: the boxes in pixels follow (in the subfigures too)

    Figure* parent = nullptr;  // a subfigure's parent; null for the root figure
    Figure& root() { return parent ? parent->root() : *this; }
    const Figure& root() const { return parent ? parent->root() : *this; }
    // the root figure's fig.axes (its _axstack): every Axes of the figure and of its subfigures, in the order they
    // were made. (A figure's own Axes are `axes`, its _localaxes.)
    const std::vector<Axes*>& allAxes() const { return root().axstack; }
    // fig.axes: the root's every Axes, a subfigure's own
    std::vector<Axes*> figureAxes() const;
    std::optional<SubplotSpec> subplotspec;  // a subfigure's cells in its parent's grid
    std::shared_ptr<transforms::Bbox> bboxRelative;  // a subfigure's box in its parent's coordinates
    std::vector<std::unique_ptr<Figure>> subfigs;
    // FigureBase.subfigures(nrows, ncols, wspace=, hspace=, width_ratios=, height_ratios=, **kwargs): the
    // subfigures in row-major order (their grid: `grid`'s shape, spacing and ratios, at left=0, right=1, bottom=0,
    // top=1)
    std::vector<Figure*> subfigures(const GridSpec& grid, const SubfigureOptions& options);
    Figure* addSubfigure(const SubplotSpec& spec, const SubfigureOptions& options);  // add_subfigure
    // SubFigure._redo_transform_rel_fig(bbox=None): its box from the ratios of the grid of its cells
    void redoTransformRelFig();
    void setSizeInches(double width, double height);  // set_size_inches(forward=False): bbox_inches.p1 = (w, h)

    double dpi;
    // _original_dpi: the one it was made with. A save uses it (savefig.dpi 'figure'), as a screen with more than one
    // pixel per logical pixel does: set_dpi changes neither.
    double originalDpi;
    // The keywords of the savefig call that ends the figure file, for every format drawn (not for a screen); what it
    // does not give comes from rcParams["savefig.*"]
    struct SaveCall {
        std::optional<double> dpi;
        bool figureDpi = false;  // dpi='figure'
        // the colours given; inside, none is 'auto', the figure's own
        std::optional<std::optional<colors::Spec>> facecolor, edgecolor;
        std::optional<bool> transparent;
        bool landscape = false;  // orientation='landscape'
        bool tight = false;
        std::optional<double> pad;
        bool layoutPad = false;  // pad_inches='layout': the constrained layout's own pads
    };
    std::optional<SaveCall> saveCall;
    std::shared_ptr<transforms::Bbox> bboxInches;
    std::shared_ptr<transforms::Affine2D> dpiScaleTrans;
    // the _interpolation_steps of Path.unit_rectangle() (shared by every Rectangle): what bar and the spans set
    std::shared_ptr<int> unitRectangleSteps = std::make_shared<int>(1);
    std::shared_ptr<transforms::TransformedBbox> bbox;
    std::shared_ptr<transforms::BboxTransformTo> transFigure;
    transforms::TransformPtr transSubfigure;
    std::unique_ptr<Rectangle> patch;
    SubplotParams subplotpars;
    std::vector<std::unique_ptr<Axes>> axes;
    std::vector<Axes*> axstack;  // (the root's: see allAxes)
    std::vector<std::unique_ptr<GridSpec>> gridspecs;  // kept alive for the axes' subplot specs
    std::vector<std::unique_ptr<Artist>> texts;         // figure texts (suptitle)
    std::vector<std::unique_ptr<Artist>> artists;       // what fig.add_artist added (patches)
    std::vector<std::unique_ptr<Artist>> images;        // fig.figimage's FigureImages
    std::vector<std::unique_ptr<Artist>> legends;       // fig.legend's Legends
    std::vector<std::unique_ptr<Artist>> detached;      // artists that were removed: they may still be named
    Artist* suptitle = nullptr;
    bool suptitleAutopos = true;  // (its y was not given: a layout places it)
    Artist* supxlabel = nullptr;
    bool supxlabelAutopos = true;  // (as the suptitle's)
    Artist* supylabel = nullptr;
    bool supylabelAutopos = true;  // (its x was not given)
    // _align_label_groups: the groups of Axes whose x labels, y labels or titles line up
    enum AlignedLabels { AlignedX, AlignedY, AlignedTitles };
    std::array<std::vector<std::vector<Axes*>>, 3> alignedGroups;
    void joinAligned(AlignedLabels which, Axes* a, Axes* b);
    const std::vector<Axes*>* alignedWith(AlignedLabels which, const Axes* ax) const;  // null: with none
    std::optional<LayoutEngine> layoutEngine;
    bool layoutOff = false;  // print_figure's layout_engine='none' while it prints (the layout is done)

    // FigureCanvasBase.get_width_height(physical=True): the canvas in whole pixels, int(size + 1e-8)
    // of the figure's box (its upper corner).
    std::array<double, 2> canvasSize() const;

    // Figure.get_tightbbox(renderer): the box around the figure's artists, in inches (the figure's
    // own box when there are none).
    transforms::Bbox tightbbox(Renderer& renderer);

    // Figure.subplots(nrows, ncols, sharex=, sharey=): the axes in row-major order. The sharing is
    // "none", "all", "row" or "col". `each` is called with every Axes as it is made (subplot_kw).
    std::vector<Axes*> subplots(int nrows, int ncols, const std::string& sharex = "none",
                                const std::string& sharey = "none", const GridSpec* ratios = nullptr, AxesKind kind = AxesKind::Rectilinear,
                                const std::function<void(Axes&)>& each = nullptr);
    // Figure.add_subplot(nrows, ncols, index): an Axes in cells num1 ... num2 (row-major, from 0) of a
    // grid of that shape: the one an Axes of the figure already uses (GridSpec._check_gridspec_exists),
    // or a new one.
    // (`kind`: its projection)
    // SubplotSpec._from_subplot_args: the cells of the grid of that shape that the figure has, or of a new one
    SubplotSpec cellsOf(int nrows, int ncols, int num1, int num2);
    Axes* addSubplot(int nrows, int ncols, int num1, int num2, AxesKind kind = AxesKind::Rectilinear);
    Axes* addSubplot(const SubplotSpec& spec, AxesKind kind = AxesKind::Rectilinear);  // add_subplot(ss): another Axes in those cells
    // Figure.add_axes((left, bottom, width, height)): an Axes at that position, in figure fractions
    Axes* addAxes(double left, double bottom, double width, double height, AxesKind kind = AxesKind::Rectilinear);
    Axes* addAxesBox(const std::array<double, 4>& points, AxesKind kind = AxesKind::Rectilinear);  // add_axes(Bbox): the box itself as the position

    // delaxes(ax): the Axes leaves the figure, kept for the names that calls gave it; false if it is not in it
    static bool remove(Axes& ax);
    // Figure.clear(): the Axes, subfigures, texts, images and legends go and the subplot parameters are the rcParams'
    // again; the figure keeps its size, colours and layout engine. What goes is kept as a removed Axes is.
    void clear();

private:
    std::vector<std::unique_ptr<Axes>> removed_;
    std::vector<std::unique_ptr<Figure>> removedSubfigs_;
    // _add_axes_internal: the Axes is the figure's (_localaxes) and the root's (_axstack)
    Axes* adopt(std::unique_ptr<Axes> ax);
    // add_subplot(nrows, ncols, index)'s grid: _check_gridspec_exists over fig.axes
    const GridSpec* existingGrid(int nrows, int ncols) const;
};

// The pixels of savefig's PNG, across and up, without drawing it (before a tight bounding box, which only a drawing tells)
std::array<double, 2> savedSize(Figure& figure, std::string* error);

// Figure.savefig as a PNG, into a trace: what FigureCanvasBase.print_figure sets for the save
// (rcParams savefig.dpi, facecolor, edgecolor, transparent, bbox 'tight' with pad_inches), then
// FigureCanvasAgg.draw: the renderer is cleared and the figure drawn. The figure is as it was
// afterwards. Returns the trace JSON (render/replay draws it to pixels); `error` says what could not
// be traced.
std::string drawAggTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         std::string* error);
// FigureCanvasQTAgg's drawing on a screen of `ratio` device pixels per logical pixel: the figure at its
// dpi times the ratio (_set_device_pixel_ratio), resized to a widget of `size` logical pixels when given
// (resizeEvent: set_size_inches(w * ratio / dpi, h * ratio / dpi, forward=False)), drawn as
// FigureCanvasAgg.draw draws it (no savefig settings), into a trace.
std::string drawScreenTrace(Figure& figure, double ratio, const std::string& locale, const std::string& fontDirectory,
                            std::string* error, std::optional<std::array<double, 2>> size = std::nullopt);
// Figure.savefig as an SVG, into a trace (render/svg_replay writes the SVG): print_figure as above,
// then FigureCanvasSVG.print_svg: the figure is drawn at 72 dpi, its images at the dpi of the save.
// FigureCanvasPdf.print_pdf: the trace of record.py's record_pdf (paths so far).
// `postscript`: for a PostScript file, whose fonts ps.fonttype sets alone.
std::string drawPdfTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         const SvgMetadata& metadata, std::string* error, bool postscript = false);
std::string drawSvgTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         const SvgMetadata& metadata,
                         const std::string& hashsalt, std::string* error);

}  // namespace calculate_plot::engine
