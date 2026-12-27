// Derived from Matplotlib 3.11.2: lib/matplotlib/figure.py (Figure, SubFigure), lib/matplotlib/backend_bases.py
// (FigureCanvasBase.print_figure, get_width_height), lib/matplotlib/_tight_bbox.py (adjust_bbox) and
// lib/matplotlib/backends/backend_agg.py (FigureCanvasAgg.draw).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/figure.hpp"

#include "support/histogram.hpp"
#include "support/raised.hpp"

#include "engine/axes.hpp"
#include "engine/image.hpp"
#include "engine/legend.hpp"
#include "engine/offsetbox.hpp"
#include "engine/text.hpp"
#include "render/replay.hpp"

#include <algorithm>
#include <cmath>
#include <optional>


namespace calculate_plot::engine {

Figure::Figure(const rc::Params& rc, const FigureOptions& o) : Artist(rc), subplotpars(SubplotParams::defaults(rc)) {
    std::array<double, 2> figsize;
    if (o.figsize) figsize = *o.figsize;
    else {
        const auto v = rc.numbers("figure.figsize");
        figsize = {v[0], v[1]};
    }
    dpi = originalDpi = o.dpi ? *o.dpi : rc.number("figure.dpi");
    const colors::Spec facecolor = o.facecolor ? *o.facecolor : colors::Spec(rc.text("figure.facecolor"));
    const colors::Spec edgecolor = o.edgecolor ? *o.edgecolor : colors::Spec(rc.text("figure.edgecolor"));
    // (pyplot.figure passes frameon=True unless told otherwise: rcParams["figure.frameon"] is for Figure() alone)
    const bool frameon = o.frameon ? *o.frameon : true;

    bboxInches = transforms::Bbox::fromBounds(0, 0, figsize[0], figsize[1]);
    dpiScaleTrans = std::make_shared<transforms::Affine2D>();
    dpiScaleTrans->scale(dpi);
    bbox = std::make_shared<transforms::TransformedBbox>(bboxInches, dpiScaleTrans);
    transFigure = std::make_shared<transforms::BboxTransformTo>(bbox);
    transSubfigure = transFigure;

    // Rectangle(xy=(0, 0), width=1, height=1, visible=frameon, facecolor=, edgecolor=, linewidth=)
    patch = std::make_unique<Rectangle>(rc, 0.0, 0.0, 1.0, 1.0);
    patch->setEdgecolor(edgecolor);
    patch->setFacecolor(facecolor);
    patch->setLinewidth(o.linewidth);
    patch->visible = frameon;
    patch->transform = transSubfigure;  // _set_artist_props
    patch->antialiased = false;
}

Figure::Figure(Figure& p, const SubplotSpec& spec, const SubfigureOptions& o)
    : Artist(p.rc()), parent(&p), subplotspec(spec), subplotpars(p.subplotpars) {
    const colors::Spec facecolor = o.facecolor ? *o.facecolor : colors::Spec(std::string("none"));
    const colors::Spec edgecolor = o.edgecolor ? *o.edgecolor : colors::Spec(rc_.text("figure.edgecolor"));
    const bool frameon = o.frameon ? *o.frameon : rc_.boolean("figure.frameon");
    dpi = p.dpi;
    originalDpi = p.originalDpi;
    dpiScaleTrans = p.dpiScaleTrans;
    unitRectangleSteps = p.unitRectangleSteps;
    transFigure = p.transFigure;
    bboxInches = p.bboxInches;  // (a subfigure has none: only its root's size is read through it)
    bboxRelative = std::make_shared<transforms::Bbox>(std::array<double, 4>{0, 0, 0, 0});  // (Bbox.null(), set at once)
    redoTransformRelFig();
    bbox = std::make_shared<transforms::TransformedBbox>(bboxRelative, p.transSubfigure);
    transSubfigure = std::make_shared<transforms::BboxTransformTo>(bbox);
    patch = std::make_unique<Rectangle>(rc_, 0.0, 0.0, 1.0, 1.0);
    patch->setEdgecolor(edgecolor);
    patch->setFacecolor(facecolor);
    patch->setLinewidth(o.linewidth);
    patch->visible = frameon;
    patch->transform = transSubfigure;
    patch->antialiased = false;
}

Figure::~Figure() = default;

void Figure::redoTransformRelFig() {
    const GridSpec& gs = *subplotspec->gridspec;
    // wr = np.asarray(gs.get_width_ratios()) (all 1 when not given); the sums are NumPy's
    const auto ratios = [](const std::vector<double>& given, int n) { return given.empty() ? std::vector<double>(std::size_t(n), 1.0) : given; };
    const std::vector<double> wr = ratios(gs.widthRatios, gs.ncols), hr = ratios(gs.heightRatios, gs.nrows);
    const auto sum = [](const std::vector<double>& v, int from, int to) {
        return support::npSum(std::vector<double>(v.begin() + from, v.begin() + to));
    };
    const int c0 = subplotspec->num1 % gs.ncols, c1 = subplotspec->num2 % gs.ncols + 1;  // colspan
    const int r1 = subplotspec->num2 / gs.ncols + 1;  // rowspan.stop
    const int r0 = subplotspec->num1 / gs.ncols;
    const double wsum = sum(wr, 0, gs.ncols), hsum = sum(hr, 0, gs.nrows);
    const double dx = sum(wr, c0, c1) / wsum;
    const double dy = sum(hr, r0, r1) / hsum;
    const double x0 = sum(wr, 0, c0) / wsum;
    const double y0 = 1 - sum(hr, 0, r1) / hsum;
    bboxRelative->setPoints({x0, y0, x0 + dx, y0 + dy});
}

Figure* Figure::addSubfigure(const SubplotSpec& spec, const SubfigureOptions& options) {
    subfigs.push_back(std::make_unique<Figure>(*this, spec, options));
    return subfigs.back().get();
}

std::vector<Figure*> Figure::subfigures(const GridSpec& grid, const SubfigureOptions& options) {
    gridspecs.push_back(std::make_unique<GridSpec>(grid));
    GridSpec& gs = *gridspecs.back();
    gs.figure = this;
    gs.left = 0, gs.right = 1, gs.bottom = 0, gs.top = 1;
    std::vector<Figure*> out;
    for (int i = 0; i < gs.nrows; ++i)
        for (int j = 0; j < gs.ncols; ++j) {  // add_subfigure(gs[i, j], **kwargs)
            out.push_back(addSubfigure(gs.cell(i, j), options));
        }
    if (!root().layoutEngine && (gs.wspace || gs.hspace)) {
        // GridSpec's wspace and hspace are ignored when a subfigure is made: its box from the grid's positions
        const GridSpec::Positions g = gs.gridPositions(root().subplotpars);
        for (int i = 0; i < gs.nrows; ++i)
            for (int j = 0; j < gs.ncols; ++j)
                out[std::size_t(i * gs.ncols + j)]->bboxRelative->setPoints(
                    transforms::Bbox::fromExtents(g.lefts[std::size_t(j)], g.bottoms[std::size_t(i)], g.rights[std::size_t(j)],
                                                  g.tops[std::size_t(i)])
                        ->points());
    }
    return out;
}

std::vector<Axes*> Figure::figureAxes() const {
    if (!parent) return axstack;
    std::vector<Axes*> out;
    for (const auto& a : axes) out.push_back(a.get());
    return out;
}

Axes* Figure::adopt(std::unique_ptr<Axes> ax) {
    axes.push_back(std::move(ax));
    root().axstack.push_back(axes.back().get());
    return axes.back().get();
}

bool Figure::remove(Axes& ax) {
    Figure& fig = ax.figure;
    const auto it = std::find_if(fig.axes.begin(), fig.axes.end(), [&](const auto& a) { return a.get() == &ax; });
    if (it == fig.axes.end()) return false;
    fig.removed_.push_back(std::move(*it));
    fig.axes.erase(it);
    std::vector<Axes*>& stack = fig.root().axstack;
    stack.erase(std::find(stack.begin(), stack.end(), &ax));
    ax.leaveGroups();
    return true;
}

void Figure::clear() {
    for (auto& f : subfigs) {
        f->clear();
        removedSubfigs_.push_back(std::move(f));
    }
    subfigs.clear();
    for (Axes* ax : figureAxes()) remove(*ax);
    for (auto* gone : {&texts, &artists, &images, &legends}) {  // (the calls after this one may still name them)
        for (auto& a : *gone) detached.push_back(std::move(a));
        gone->clear();
    }
    suptitle = supxlabel = supylabel = nullptr;
    subplotpars = SubplotParams::defaults(rc_);
}

void Figure::joinAligned(AlignedLabels which, Axes* a, Axes* b) {
    auto& groups = alignedGroups[which];
    const auto groupOf = [&](Axes* ax) {
        for (std::size_t i = 0; i < groups.size(); ++i)
            if (std::find(groups[i].begin(), groups[i].end(), ax) != groups[i].end()) return i;
        groups.push_back({ax});
        return groups.size() - 1;
    };
    const std::size_t i = groupOf(a), j = groupOf(b);
    if (i == j) return;
    groups[i].insert(groups[i].end(), groups[j].begin(), groups[j].end());
    groups.erase(groups.begin() + std::ptrdiff_t(j));
}

const std::vector<Axes*>* Figure::alignedWith(AlignedLabels which, const Axes* ax) const {
    for (const auto& group : alignedGroups[which])
        if (std::find(group.begin(), group.end(), ax) != group.end()) return &group;
    return nullptr;
}

const GridSpec* Figure::existingGrid(int nrows, int ncols) const {
    for (const Axes* a : figureAxes())
        if (a->subplotSpec && a->subplotSpec->gridspec->nrows == nrows && a->subplotSpec->gridspec->ncols == ncols)
            return a->subplotSpec->gridspec;
    return nullptr;
}

std::vector<Axes*> Figure::subplots(int nrows, int ncols, const std::string& sharex, const std::string& sharey, const GridSpec* ratios, AxesKind kind,
                                    const std::function<void(Axes&)>& each) {
    gridspecs.push_back(std::make_unique<GridSpec>(nrows, ncols));
    gridspecs.back()->figure = this;
    if (ratios) {  // width_ratios / height_ratios
        gridspecs.back()->widthRatios = ratios->widthRatios, gridspecs.back()->widthRatiosInt = ratios->widthRatiosInt;
        gridspecs.back()->heightRatios = ratios->heightRatios, gridspecs.back()->heightRatiosInt = ratios->heightRatiosInt;
    }
    const GridSpec& gs = *gridspecs.back();
    std::vector<Axes*> out;
    // GridSpecBase.subplots: each Axes shares with the first one of the grid, of its row or of its column
    const auto sharedWith = [&](const std::string& share, int row, int col) -> Axes* {
        if (share == "none" || out.empty()) return nullptr;
        const int index = share == "all" ? 0 : share == "row" ? row * ncols : col;
        return std::size_t(index) < out.size() ? out[std::size_t(index)] : nullptr;
    };
    for (int row = 0; row < nrows; ++row)
        for (int col = 0; col < ncols; ++col) {
            Axes* const withX = sharedWith(sharex, row, col);
            Axes* const withY = sharedWith(sharey, row, col);
            Axes* ax = adopt(std::make_unique<Axes>(rc_, *this, gs.cell(row, col), kind));
            if (ax->three) {
                if (withX) ax->three->holder(0).shareAfter(true, withX->three->holder(0));
                if (withY) ax->three->holder(1).shareAfter(true, withY->three->holder(1));
                if (withX || withY) ax->three->clear();  // (matplotlib shares while it makes them)
            } else {
                if (withX) ax->share(true, *withX);
                if (withY) ax->share(false, *withY);
            }
            out.push_back(ax);
            if (each) each(*ax);
        }
    // turn off redundant tick labeling
    if (sharex == "col" || sharex == "all")
        for (Axes* ax : out) ax->labelOuter(true);
    if (sharey == "row" || sharey == "all")
        for (Axes* ax : out) ax->labelOuter(false);
    return out;
}

SubplotSpec Figure::cellsOf(int nrows, int ncols, int num1, int num2) {
    const GridSpec* gs = existingGrid(nrows, ncols);
    if (!gs) {
        gridspecs.push_back(std::make_unique<GridSpec>(nrows, ncols));
        gridspecs.back()->figure = this;
        gs = gridspecs.back().get();
    }
    return SubplotSpec{gs, num1, num2};
}

Axes* Figure::addSubplot(int nrows, int ncols, int num1, int num2, AxesKind kind) {
    return adopt(std::make_unique<Axes>(rc_, *this, cellsOf(nrows, ncols, num1, num2), kind));
}

Axes* Figure::addSubplot(const SubplotSpec& spec, AxesKind kind) {
    return adopt(std::make_unique<Axes>(rc_, *this, spec, kind));
}

Axes* Figure::addAxes(double left, double bottom, double width, double height, AxesKind kind) {
    return adopt(std::make_unique<Axes>(rc_, *this, transforms::Bbox::fromBounds(left, bottom, width, height), std::nullopt, kind));
}

Axes* Figure::addAxesBox(const std::array<double, 4>& points, AxesKind kind) {
    return adopt(std::make_unique<Axes>(rc_, *this, std::make_shared<transforms::Bbox>(points), std::nullopt, kind));
}

void Figure::draw(Renderer& renderer) {
    if (!visible) return;
    // _get_draw_artists: the children but the patch, sorted by zorder (stable)
    std::vector<Artist*> children;
    for (auto& a : artists) children.push_back(a.get());
    for (auto& a : axes) children.push_back(a.get());
    for (auto& t : texts) children.push_back(t.get());
    for (auto& im : images) children.push_back(im.get());
    for (auto& l : legends) children.push_back(l.get());
    for (auto& f : subfigs) children.push_back(f.get());
    children.erase(std::remove_if(children.begin(), children.end(), [](const Artist* a) { return a->animated; }), children.end());
    std::stable_sort(children.begin(), children.end(), [](const Artist* a, const Artist* b) { return a->zorder < b->zorder; });
    // ... and each Axes, then its child Axes, placed (apply_aspect with its locator) before anything is drawn
    for (auto& ax : axes) {
        ax->applyAspect();
        for (auto& inner : ax->childAxes) inner->applyAspect();
    }
    if (parent) {  // SubFigure.draw
        renderer.openGroup("subfigure", gid);
        patch->draw(renderer);
        drawListCompositingImages(renderer, bbox, children);
        renderer.closeGroupAfterChildren("subfigure");
        return;
    }
    renderer.openGroup("figure", gid);
    // the layout engine places the Axes (a ValueError it raises is ignored there)
    if (!axstack.empty() && layoutEngine && !layoutOff) {
        std::string error;
        if (!subfigs.empty() && layoutEngine->kind == LayoutEngine::Kind::Tight)
            renderer.unsupported("the tight layout of subfigures is not supported yet");
        else if (layoutEngine->kind == LayoutEngine::Kind::Constrained) {
            if (!executeConstrainedLayout(*this, renderer, layoutEngine->constrained, &error)) support::noteRaised(error);
        } else if (layoutEngine->kind == LayoutEngine::Kind::Tight) {
            // TightLayoutEngine.execute: get_tight_layout_figure, then subplots_adjust with what it gives
            if (const auto adjustment = tightLayoutParameters(*this, renderer, layoutEngine->tight))
                if (!subplotsAdjust(*this, *adjustment, &error)) support::noteRaised(error);
        }
    }
    patch->draw(renderer);
    drawListCompositingImages(renderer, bbox, children);
    renderer.closeGroupAfterChildren("figure");
}

void Figure::setDpi(double value) {
    if (value == dpi) return;
    dpi = value;
    *dpiScaleTrans = transforms::Affine2D();
    dpiScaleTrans->scale(dpi);
    // (a subfigure's dpi is its parent's)
    std::vector<Figure*> pending;
    for (auto& f : subfigs) pending.push_back(f.get());
    while (!pending.empty()) {
        Figure* f = pending.back();
        pending.pop_back();
        f->dpi = value;
        for (auto& g : f->subfigs) pending.push_back(g.get());
    }
}

void Figure::setSizeInches(double width, double height) {
    const auto p = bboxInches->points();
    bboxInches->setPoints({p[0], p[1], width, height});
}

std::array<double, 2> Figure::canvasSize() const {
    const auto p = bbox->points();
    const auto whole = [](double v) { return double(static_cast<long long>(std::min(v, 1e15) + 1e-8)); };  // (int(): what fits)
    return {whole(std::max(p[0], p[2])), whole(std::max(p[1], p[3]))};
}

transforms::Bbox Figure::tightbbox(Renderer& renderer) {
    std::vector<transforms::Bbox> bb;
    // The children that are not Axes, visible and in the layout: the texts and the legends (the patch
    // is not in the layout). get_tightbbox is a text's window extent (nothing clips it), a legend's box's.
    for (auto& t : texts)
        if (t->visible && t->inLayout) bb.push_back(static_cast<Text&>(*t).windowExtent(renderer));
    for (auto& a : artists)
        if (a->visible && a->inLayout) {
            if (auto* t = dynamic_cast<Text*>(a.get())) bb.push_back(t->windowExtent(renderer));
            if (auto* l = dynamic_cast<Line2D*>(a.get())) bb.push_back(l->windowExtent(renderer.dpi()));
            if (auto* p = dynamic_cast<Patch*>(a.get())) bb.push_back(p->windowExtent());
            if (auto* o = dynamic_cast<OffsetBox*>(a.get())) bb.push_back(o->windowExtent(renderer));
            if (auto* o = dynamic_cast<AnnotationBbox*>(a.get())) bb.push_back(o->windowExtent(renderer));
            if (auto* c = dynamic_cast<Collection*>(a.get()))  // Collection.get_window_extent
                bb.push_back(transforms::Bbox(c->dataLim(std::make_shared<transforms::IdentityTransform>()).points));
        }
    for (auto& l : legends)
        if (l->visible && l->inLayout) bb.push_back(static_cast<Legend&>(*l).tightbbox(renderer));
    // a subfigure's, in pixels
    for (auto& f : subfigs)
        if (f->visible) bb.push_back(f->tightbbox(renderer));
    for (Axes* ax : figureAxes())
        if (ax->visible)
            if (auto b = ax->tightbbox(renderer, false)) bb.push_back(*b);
    std::vector<transforms::Bbox> sized;
    for (const auto& b : bb)
        if (std::isfinite(b.width()) && std::isfinite(b.height()) && (b.width() != 0 || b.height() != 0)) sized.push_back(b);
    if (parent) return sized.empty() ? transforms::Bbox(bbox->points()) : transforms::unionOf(sized);
    if (sized.empty()) return transforms::Bbox(bboxInches->points());
    // TransformedBbox(Bbox.union(bb), dpi_scale_trans.inverted())
    const auto u = std::make_shared<transforms::Bbox>(transforms::unionOf(sized).points());
    return transforms::Bbox(transforms::TransformedBbox(u, dpiScaleTrans->inverted()).points());
}

namespace {

// What rcParams["savefig.*"] ask of a save (Figure.savefig and FigureCanvasBase.print_figure).
struct SaveOptions {
    double dpi = 0;
    std::optional<colors::Spec> facecolor, edgecolor;  // unset: 'auto', the figure's own
    bool faceGiven = false, edgeGiven = false;         // by the savefig call: a transparent save keeps them
    bool transparent = false, tight = false;
    double wPad = 0, hPad = 0;  // inches around the tight box
};

bool saveOptions(const Figure& figure, SaveOptions* o, std::string* error) {
    const rc::Params& rc = figure.rc();
    const auto& dpi = rc.value("savefig.dpi");
    o->dpi = dpi.isNumber() ? dpi.asNumber() : figure.originalDpi;  // or 'figure'
    if (!(o->dpi > 0)) return *error = "rc savefig.dpi must be positive", false;
    for (const bool face : {true, false}) {
        const std::string key = face ? "savefig.facecolor" : "savefig.edgecolor";
        const support::Json& value = rc.value(key);
        if (value.isString()) {
            if (value.asString() != "auto") (face ? o->facecolor : o->edgecolor) = colors::Spec(value.asString());
        } else {  // (r, g, b) or (r, g, b, a)
            std::vector<double> parts;
            for (const support::Json& part : (value.isArray() ? value : value.members()[0].second).items()) parts.push_back(part.asNumber());
            (face ? o->facecolor : o->edgecolor) = colors::Spec(parts);
        }
    }
    o->transparent = rc.boolean("savefig.transparent");
    o->tight = rc.value("savefig.bbox").isString();  // 'tight', or None ('standard' is stored as None)
    o->wPad = o->hPad = rc.number("savefig.pad_inches");
    if (const auto& call = figure.saveCall) {
        if (call->figureDpi) o->dpi = figure.originalDpi;
        if (call->dpi) o->dpi = *call->dpi;
        if (call->facecolor) o->facecolor = *call->facecolor, o->faceGiven = true;
        if (call->edgecolor) o->edgecolor = *call->edgecolor, o->edgeGiven = true;
        if (call->transparent) o->transparent = *call->transparent;
        o->tight = o->tight || call->tight;
        if (call->pad) o->wPad = o->hPad = *call->pad;
        if (call->layoutPad && figure.layoutEngine && figure.layoutEngine->kind == LayoutEngine::Kind::Constrained)
            o->wPad = figure.layoutEngine->constrained.wPad, o->hPad = figure.layoutEngine->constrained.hPad;
    }
    return true;
}

// The figure as the save wants it (its dpi and its colours), put back when the save is done.
class Saving {
public:
    Saving(Figure& figure, const SaveOptions& o) : figure_(figure), dpi_(figure.dpi), patch_(figure.patch->colorState()) {
        figure.setDpi(o.dpi);
        std::optional<colors::Spec> face = o.facecolor, edge = o.edgecolor;
        if (o.transparent) {
            // Figure.savefig(transparent=True): the Axes' patches lose their colours for the save, and
            // so does the figure's (facecolor and edgecolor default to 'none', before the rcParams)
            // (and the subfigures' patches, and those of their Axes, face and edge)
            std::vector<Figure*> pending;
            for (auto& f : figure.subfigs) pending.push_back(f.get());
            while (!pending.empty()) {
                Figure* f = pending.back();
                pending.pop_back();
                subfigs_.push_back({f->patch.get(), f->patch->colorState()});
                f->patch->setFacecolor(std::string("none")), f->patch->setEdgecolor(std::string("none"));
                for (auto& ax : f->axes) {
                    subfigs_.push_back({ax->patch.get(), ax->patch->colorState()});
                    ax->patch->setFacecolor(std::string("none")), ax->patch->setEdgecolor(std::string("none"));
                }
                for (auto& g : f->subfigs) pending.push_back(g.get());
            }
            for (Axes* ax : figure.axstack) {
                axes_.push_back(ax->patch->colorState());
                ax->patch->setFacecolor(std::string("none"));  // (its edge has no colour as it is)
            }
            if (!o.faceGiven) face = colors::Spec(std::string("none"));
            if (!o.edgeGiven) edge = colors::Spec(std::string("none"));
        }
        if (face) figure.patch->setFacecolor(face);
        if (edge) figure.patch->setEdgecolor(edge);
    }
    ~Saving() {
        figure_.patch->setColorState(patch_);
        for (std::size_t i = axes_.size(); i-- > 0;) figure_.axstack[i]->patch->setColorState(axes_[i]);
        for (std::size_t i = subfigs_.size(); i-- > 0;) subfigs_[i].first->setColorState(subfigs_[i].second);
        figure_.setDpi(dpi_);
    }
    Saving(const Saving&) = delete;
    Saving& operator=(const Saving&) = delete;

private:
    Figure& figure_;
    double dpi_;
    Patch::Colors patch_;
    std::vector<Patch::Colors> axes_;
    std::vector<std::pair<Patch*, Patch::Colors>> subfigs_;
};

// _tight_bbox.adjust_bbox: until it is put back, the figure is the part `inches` of itself (its box
// in inches from the origin, the figure coordinates shifted, the patch covering the new box). The
// fixed dpi matplotlib passes is the figure's own at that moment (the save's for Agg, 72 for SVG),
// so its dpi_scale is 1.
class AdjustedBbox {
public:
    AdjustedBbox(Figure& figure, const std::array<double, 4>& inches)
        : figure_(figure), bboxInches_(figure.bboxInches), bbox_(figure.bbox), boxout_(figure.transFigure->boxout()) {
        // every Axes keeps its active position: ax.apply_aspect = lambda pos=None: None
        for (Axes* ax : figure.axstack) ax->aspectFrozen = true;
        auto tr = std::make_shared<transforms::Affine2D>();
        tr->scale(figure.dpi);
        figure.bboxInches = transforms::Bbox::fromBounds(0, 0, inches[2] - inches[0], inches[3] - inches[1]);
        const auto p0 = tr->transform(inches[0], inches[1]);
        const auto old = figure.bbox->points();
        const double w1 = old[2] - old[0], h1 = old[3] - old[1];
        figure.transFigure->setBoxout(transforms::Bbox::fromBounds(-p0[0], -p0[1], w1, h1));
        figure.bbox = std::make_shared<transforms::TransformedBbox>(figure.bboxInches, tr);
        Rectangle& patch = *figure.patch;
        patch.x0 = p0[0] / w1, patch.y0 = p0[1] / h1;
        patch.width = figure.bbox->width() / w1, patch.height = figure.bbox->height() / h1;
    }
    ~AdjustedBbox() {  // restore_bbox
        for (Axes* ax : figure_.axstack) ax->aspectFrozen = false;
        figure_.bbox = bbox_;
        figure_.bboxInches = bboxInches_;
        figure_.transFigure->setBoxout(boxout_);
        Rectangle& patch = *figure_.patch;
        patch.x0 = patch.y0 = 0, patch.width = patch.height = 1;
    }
    AdjustedBbox(const AdjustedBbox&) = delete;
    AdjustedBbox& operator=(const AdjustedBbox&) = delete;

private:
    Figure& figure_;
    std::shared_ptr<transforms::Bbox> bboxInches_;
    std::shared_ptr<transforms::TransformedBbox> bbox_;
    transforms::BboxPtr boxout_;
};

// print_figure's figure._cm_set(layout_engine='none') while it prints: the layout is not done again
class LayoutOff {
public:
    explicit LayoutOff(Figure& figure) : figure_(figure), was_(figure.layoutOff) { figure.layoutOff = true; }
    ~LayoutOff() { figure_.layoutOff = was_; }
    LayoutOff(const LayoutOff&) = delete;
    LayoutOff& operator=(const LayoutOff&) = delete;

private:
    Figure& figure_;
    bool was_;
};

// The tight box of the figure as `renderer` measures it, grown by the pad (Bbox.padded), in inches.
std::array<double, 4> paddedTightBbox(Figure& figure, Renderer& renderer, const SaveOptions& o) {
    const auto p = figure.tightbbox(renderer).points();
    return {p[0] + -o.wPad, p[1] + -o.hPad, p[2] + o.wPad, p[3] + o.hPad};
}

}  // namespace

std::array<double, 2> savedSize(Figure& figure, std::string* error) {
    SaveOptions o;
    if (!saveOptions(figure, &o, error)) return {0, 0};
    const Saving saving(figure, o);
    return figure.canvasSize();
}

std::string drawAggTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         std::string* error) {
    SaveOptions o;
    if (!saveOptions(figure, &o, error)) return {};
    const Saving saving(figure, o);
    // FigureCanvasAgg.get_renderer: RendererAgg(w, h, dpi) of the canvas' whole pixels
    const auto renderer = [&] {
        const auto size = figure.canvasSize();
        return AggTraceRenderer(size[0], size[1], figure.dpi, figure.rc(), locale, fontDirectory);
    };
    std::optional<AdjustedBbox> adjusted;
    if (figure.layoutEngine || o.tight) {
        // print_figure draws the figure once with drawing disabled, with the renderer of the save: its layout
        // engine places the Axes there. Then a tight save makes the figure its tight box.
        AggTraceRenderer layout = renderer();
        figure.draw(layout);
        if (!layout.error().empty()) return *error = layout.error(), std::string();
        if (!support::raised().empty()) return *error = support::raised(), std::string();
        if (o.tight) {
            const auto inches = paddedTightBbox(figure, layout, o);
            if (!layout.error().empty()) return *error = layout.error(), std::string();
            adjusted.emplace(figure, inches);
        }
    }
    const LayoutOff off(figure);  // (the layout is done)
    AggTraceRenderer final = renderer();
    final.clear();
    figure.draw(final);
    final.stopRasterizing();  // _finalize_rasterization
    *error = final.error();
    return final.trace();
}

std::string drawScreenTrace(Figure& figure, double ratio, const std::string& locale, const std::string& fontDirectory,
                            std::string* error, std::optional<std::array<double, 2>> widget) {
    if (ratio != 1) figure.setDpi(figure.originalDpi * ratio);  // _set_device_pixel_ratio
    if (widget) {
        const double dpival = figure.dpi;
        figure.setSizeInches((*widget)[0] * ratio / dpival, (*widget)[1] * ratio / dpival);
    }
    const auto size = figure.canvasSize();
    AggTraceRenderer renderer(size[0], size[1], figure.dpi, figure.rc(), locale, fontDirectory);
    renderer.clear();
    figure.draw(renderer);
    *error = renderer.error();
    return renderer.trace();
}

// MixedModeRenderer's start_rasterizing / stop_rasterizing: the rasterized artists drawn by Agg at the dpi of the
// save (the figure's dpi switched meanwhile) on a canvas of the figure's size, then the part with any alpha
// placed as an image of the vector renderer (rows bottom first)
template <typename VectorRenderer>
void drawRasterized(Figure& figure, VectorRenderer& final, const std::vector<Artist*>& artists, double imageDpi, const std::string& locale,
                    const std::string& fontDirectory, std::optional<AdjustedBbox>* tight, const std::array<double, 4>& tightInches) {
    const double figdpi = figure.dpi;
    const auto inches = figure.bboxInches->points();
    // process_figure_for_rasterizing: a tight box is put back and set again for the other dpi
    const auto setDpi = [&](double dpi) {
        const bool again = tight->has_value();
        figure.setDpi(dpi);
        tight->reset();
        if (again) tight->emplace(figure, tightInches);
    };
    setDpi(imageDpi);
    const double width = inches[2] * imageDpi, height = inches[3] * imageDpi;
    AggTraceRenderer raster(width, height, imageDpi, figure.rc(), locale, fontDirectory);
    raster.clear();
    for (Artist* a : artists) a->draw(raster);
    setDpi(figdpi);
    if (!raster.error().empty()) return final.unsupported(raster.error());
    const auto replayed = render::replayTrace(raster.trace());
    if (!replayed.error.empty()) return final.unsupported(replayed.error);
    const png::Image& img = replayed.image;
    int x0 = img.width, x1 = -1, y0 = img.height, y1 = -1;  // cbook._get_nonzero_slices of the alpha
    for (int y = 0; y < img.height; ++y)
        for (int x = 0; x < img.width; ++x)
            if (img.rgba[(std::size_t(y) * img.width + x) * 4 + 3] != 0) {
                x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y);
            }
    if (x1 < 0) return;
    RgbaImage cropped;
    cropped.width = x1 - x0 + 1;
    cropped.height = y1 - y0 + 1;
    for (int y = y1; y >= y0; --y)  // cropped_img[::-1]
        for (int x = x0; x <= x1; ++x)
            for (int k = 0; k < 4; ++k) cropped.rgba.push_back(img.rgba[(std::size_t(y) * img.width + x) * 4 + k]);
    final.drawImage(final.newGc(), x0 * figdpi / imageDpi, (height - (y1 + 1)) * figdpi / imageDpi, cropped, std::nullopt);
}

std::string drawPdfTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         const SvgMetadata& metadata, std::string* error, bool postscript) {
    SaveOptions o;
    if (!saveOptions(figure, &o, error)) return {};
    const Saving saving(figure, o);
    // print_pdf: the figure at 72 dpi (points), drawn on a page of its size in inches; its images at the
    // dpi it had
    const auto renderer = [&] {
        const double dpi = figure.dpi;
        figure.setDpi(72);
        const auto inches = figure.bboxInches->points();
        return PdfTraceRenderer(inches[2], inches[3], dpi, figure.rc(), locale, fontDirectory, metadata, postscript);
    };
    std::optional<AdjustedBbox> adjusted;
    std::array<double, 4> tightInches{};
    if (figure.layoutEngine || o.tight) {
        // as print_svg: the layout is done with drawing disabled on the renderer print_pdf makes, at 72 dpi
        // (FigureCanvasPdf.fixed_dpi)
        PdfTraceRenderer layout = renderer();
        figure.draw(layout);
        if (!layout.error().empty()) return *error = layout.error(), std::string();
        if (!support::raised().empty()) return *error = support::raised(), std::string();
        if (o.tight) {
            tightInches = paddedTightBbox(figure, layout, o);
            if (!layout.error().empty()) return *error = layout.error(), std::string();
            adjusted.emplace(figure, tightInches);
        }
        figure.setDpi(o.dpi);  // print_figure sets the dpi again before printing
    }
    const LayoutOff off(figure);  // (the layout is done)
    const double imageDpi = figure.dpi;
    PdfTraceRenderer final = renderer();
    final.rasterize = [&](const std::vector<Artist*>& artists) {
        drawRasterized(figure, final, artists, imageDpi, locale, fontDirectory, &adjusted, tightInches);
    };
    figure.draw(final);
    final.stopRasterizing();  // _finalize_rasterization
    *error = final.error();
    return final.trace();
}

std::string drawSvgTrace(Figure& figure, const std::string& locale, const std::string& fontDirectory,
                         const SvgMetadata& metadata,
                         const std::string& hashsalt, std::string* error) {
    SaveOptions o;
    if (!saveOptions(figure, &o, error)) return {};
    const Saving saving(figure, o);
    // print_svg: the figure at 72 dpi, drawn on a canvas of its size in points; its images at the
    // dpi it had
    const auto renderer = [&] {
        const double dpi = figure.dpi;
        figure.setDpi(72);
        const auto inches = figure.bboxInches->points();
        return SvgTraceRenderer(inches[2] * 72, inches[3] * 72, dpi, figure.rc(), locale, fontDirectory, metadata, hashsalt);
    };
    std::optional<AdjustedBbox> adjusted;
    std::array<double, 4> tightInches{};
    if (figure.layoutEngine || o.tight) {
        // print_figure gets its renderer from print_svg, which leaves the figure at 72 dpi: the
        // figure is drawn with drawing disabled (its layout engine placing the Axes) and measured there
        // (FigureCanvasSVG.fixed_dpi is 72)
        SvgTraceRenderer layout = renderer();
        figure.draw(layout);
        if (!layout.error().empty()) return *error = layout.error(), std::string();
        if (!support::raised().empty()) return *error = support::raised(), std::string();
        if (o.tight) {
            tightInches = paddedTightBbox(figure, layout, o);
            if (!layout.error().empty()) return *error = layout.error(), std::string();
            adjusted.emplace(figure, tightInches);
        }
        figure.setDpi(o.dpi);  // print_figure sets the dpi again before printing
    }
    const LayoutOff off(figure);  // (the layout is done)
    const double imageDpi = figure.dpi;
    SvgTraceRenderer final = renderer();
    final.rasterize = [&](const std::vector<Artist*>& artists) {
        drawRasterized(figure, final, artists, imageDpi, locale, fontDirectory, &adjusted, tightInches);
    };
    figure.draw(final);
    final.stopRasterizing();  // _finalize_rasterization
    *error = final.error();
    return final.trace();
}

}  // namespace calculate_plot::engine
