// Derived from Matplotlib 3.11.2: lib/matplotlib/artist.py, lib/matplotlib/patches.py (Patch,
// Rectangle, Polygon, StepPatch, Wedge, Shadow), lib/matplotlib/lines.py (dash patterns), lib/matplotlib/cbook.py
// (contiguous_regions).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/artist.hpp"

#include "engine/path_effects.hpp"

#include "agg/path_queries.h"

#include "rc/rc_params.hpp"
#include "support/histogram.hpp"
#include "support/pynum.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::engine {

std::pair<double, std::optional<std::vector<double>>> dashPattern(const std::string& style, const rc::Params& rc) {
    if (style == "solid" || style == "None") return {0.0, std::nullopt};
    if (style == "dashed" || style == "dashdot" || style == "dotted") {
        // dashes and dashdot styles: the rcParams lines.<style>_pattern, offset 0
        return {0.0, rc.numbers("lines." + style + "_pattern")};
    }
    return {0.0, std::nullopt};
}

std::pair<double, std::optional<std::vector<double>>> dashPattern(double offset, const std::optional<std::vector<double>>& onoff) {
    if (onoff) {
        const double sum = support::pythonSum(*onoff, std::vector<bool>(onoff->size(), false));  // sum(dashes)
        if (sum != 0) offset = support::divmod(offset, sum).second;
    }
    return {offset, onoff};
}

std::pair<double, std::optional<std::vector<double>>> scaleDashes(
    const std::pair<double, std::optional<std::vector<double>>>& pattern, double lw, const rc::Params& rc) {
    if (!rc.boolean("lines.scale_dashes")) return pattern;
    std::pair<double, std::optional<std::vector<double>>> out{pattern.first * lw, std::nullopt};
    if (pattern.second) {
        std::vector<double> scaled;
        for (double x : *pattern.second) scaled.push_back(x * lw);
        out.second = scaled;
    }
    return out;
}

std::pair<double, std::optional<std::vector<double>>> inverseDashes(double offset, const std::vector<double>& dashes) {
    // the last gap goes to the start of the sequence, and the offset skips it
    std::vector<double> gaps(dashes);
    std::rotate(gaps.begin(), gaps.end() - 1, gaps.end());
    return {offset + dashes.back(), gaps};
}

void Artist::setGcClip(GC& gc) const {
    if (clipOn) {
        if (clipBox) {
            const auto p = clipBox->points();
            gc.cliprect = std::array<double, 4>{p[0], p[1], p[2], p[3]};
            gc.cliprectIdentity = clipBox;
        }
        gc.clippath = clipPath;
        if (clipPath && clipPath->patch) {
            gc.clippath = ClipPath{clipPath->patch->path(), clipPath->patch->fullTransform()};
            gc.clippath->identity = clipPath->identity;
        }
        // TransformedPath.get_transformed_path_and_affine: what is not affine is applied to the path here
        // and what is composed is one matrix (get_affine)
        if (gc.clippath && !gc.clippath->affine->isAffine2DBase()) {
            if (!gc.clippath->affine->isAffine()) gc.clippath->path = transformPathNonAffine(gc.clippath->path, *gc.clippath->affine);
            gc.clippath->affine = std::make_shared<transforms::Affine2D>(gc.clippath->affine->matrix());
        }
    } else {
        gc.cliprect.reset();
        gc.cliprectIdentity.reset();
        gc.clippath.reset();
    }
}

// Patch.__init__ with its defaults, in its order: edge colour, face colour, line style, line width.
Artist::Artist(const rc::Params& rc) : pathEffects(rc.pathEffects), rc_(rc) {
    if (const auto& s = rc.value("path.sketch"); !s.isNull()) {
        const std::vector<double> v = rc.numbers("path.sketch");
        sketch = std::array<double, 3>{v[0], v[1], v[2]};
    }
}

Patch::Patch(const rc::Params& rc) : Artist(rc), antialiased(rc.boolean("patch.antialiased")) {
    zorder = 1;
    hatchLinewidth_ = rc.number("hatch.linewidth");
    setEdgecolor(std::nullopt);
    setHatchcolor(std::nullopt);
    setFacecolor(std::nullopt);
    setLinestyle("solid");
    setLinewidth(std::nullopt);
}

void Patch::setEdgecolor(const std::optional<colors::Spec>& color) {
    originalEdgecolor_ = color;
    applyEdgecolor();
}

void Patch::applyEdgecolor() {
    colors::Spec c;
    if (originalEdgecolor_) c = *originalEdgecolor_;
    else if (rc_.boolean("patch.force_edgecolor") || !fill_ || edgeDefault_) c = rc_.text("patch.edgecolor");
    else c = std::string("none");
    edgecolor_ = *colors::toRgba(c, alpha, rc_, nullptr);
    edgeAlphaInt_ = colors::alphaIsInt(c, alpha, alphaInt_, rc_);
}

void Patch::setFacecolor(const std::optional<colors::Spec>& color) {
    originalFacecolor_ = color;
    applyFacecolor();
}

void Patch::applyFacecolor() {
    const colors::Spec c = originalFacecolor_ ? *originalFacecolor_ : colors::Spec(rc_.text("patch.facecolor"));
    facecolor_ = *colors::toRgba(c, fill_ ? alpha : std::optional<double>(0.0), rc_, nullptr);
    faceAlphaInt_ = fill_ ? colors::alphaIsInt(c, alpha, alphaInt_, rc_) : true;  // (alpha 0 when not filled)
}

void Patch::setHatchcolor(const std::optional<colors::Spec>& color) {
    originalHatchcolor_ = color;
    applyHatchcolor();
}

void Patch::applyHatchcolor() {
    // _set_hatchcolor: None is rcParams["hatch.color"]; 'edge' is kept as such, a colour takes the alpha
    const colors::Spec c = originalHatchcolor_ ? *originalHatchcolor_ : colors::Spec(rc_.text("hatch.color"));
    const auto* name = std::get_if<std::string>(&c);
    hatchFollowsEdge_ = name && *name == "edge";
    if (!hatchFollowsEdge_) hatchcolor_ = *colors::toRgba(c, alpha, rc_, nullptr);
}

std::vector<double> Patch::hatchcolor() const {
    // get_hatchcolor: 'edge' is the edge colour, or rcParams["patch.edgecolor"] when that is transparent
    colors::Rgba c = hatchcolor_;
    if (hatchFollowsEdge_) c = edgecolor_[3] == 0 ? *colors::toRgba(rc_.text("patch.edgecolor"), std::nullopt, rc_, nullptr) : edgecolor_;
    return std::vector<double>(c.begin(), c.end());
}

void Patch::setEdgegapcolor(const std::optional<colors::Spec>& color) {
    gapcolor_.reset();
    if (color) gapcolor_ = *colors::toRgba(*color, alpha, rc_, nullptr);
}

void Patch::setAlpha(std::optional<double> a, bool isInt) {
    alpha = a;
    alphaInt_ = a && isInt;
    applyFacecolor();
    applyEdgecolor();
    applyHatchcolor();
}

void Patch::setFill(bool b) {
    fill_ = b;
    applyFacecolor();
    applyEdgecolor();
    applyHatchcolor();
}

void Patch::setLinewidth(std::optional<double> w) {
    linewidth_ = w ? *w : rc_.number("patch.linewidth");
    dashes_ = scaleDashes(unscaledDashes_, linewidth_, rc_);
}

void Patch::updateFrom(const Patch& o) {
    // Artist.update_from: of what it copies only the alpha shows in a legend's handle, the one use
    // of this (the transform and the clip are set anew there; a span cannot be hidden or sketched), and the path effects
    alpha = o.alpha;
    pathEffects = o.pathEffects;
    // Patch.update_from: the colours as resolved and the dashes (not the line style's name, nor
    // antialiasing, cap or join), then set_linewidth, which scales the dashes. (It also copies the
    // colours as they were set and the fill: only a later change of alpha or fill would read them.)
    edgecolor_ = o.edgecolor_;
    facecolor_ = o.facecolor_;
    faceAlphaInt_ = o.faceAlphaInt_;
    edgeAlphaInt_ = o.edgeAlphaInt_;
    faceNumpy_ = o.faceNumpy_;
    gapcolor_ = o.gapcolor_;
    hatch_ = o.hatch_;  // and the hatch with its colour (not its line width)
    hatchNumpy_ = o.hatchNumpy_;
    hatchFollowsEdge_ = o.hatchFollowsEdge_;
    hatchcolor_ = o.hatchcolor_;
    originalHatchcolor_ = o.originalHatchcolor_;
    unscaledDashes_ = o.unscaledDashes_;
    setLinewidth(o.linewidth_);
}

void Patch::setLinestyle(const std::string& style) {
    linestyle_ = (style == " " || style == "" || style == "none") ? "None" : style;
    unscaledDashes_ = dashPattern(linestyle_, rc_);
    dashes_ = scaleDashes(unscaledDashes_, linewidth_, rc_);
}

void Patch::setDashPattern(double offset, const std::optional<std::vector<double>>& onoff) {
    linestyle_ = "dash pattern";  // (a tuple: never 'None')
    unscaledDashes_ = dashPattern(offset, onoff);
    dashes_ = scaleDashes(unscaledDashes_, linewidth_, rc_);
}

void Patch::draw(Renderer& renderer) {
    if (!visible) return;
    // get_transform: the patch's own transform, then the artist's; all affine so far.
    const auto t = transforms::compose(patchTransform(), transform);
    std::optional<std::vector<double>> face;
    if (facecolor_[3] != 0) face = std::vector<double>(facecolor_.begin(), facecolor_.end());
    drawPaths(renderer, {{transformPathNonAffine(path(), *t), t->matrix(), face}});
}

std::optional<bool> Artist::drawnSnap(const Renderer& renderer) const {
    return renderer.rc().boolean("path.snap") ? snap : std::optional<bool>(false);
}

void Patch::drawPaths(Renderer& renderer, const std::vector<DrawPathArgs>& args) {
    renderer.openGroup("patch", gid);
    GC gc = renderer.newGc();
    double lw = linewidth_;
    if (edgecolor_[3] == 0 || linestyle_ == "None") lw = 0;
    gc.linewidth = lw;
    gc.capstyle = capstyle;
    gc.joinstyle = joinstyle;
    gc.antialiased = antialiased;
    setGcClip(gc);
    gc.url = url;
    gc.snap = drawnSnap(renderer);
    gc.setAlpha(alpha);
    if (sketch) gc.setSketch((*sketch)[0], (*sketch)[1], (*sketch)[2]);
    gc.setForeground(std::vector<double>(edgecolor_.begin(), edgecolor_.end()));
    if (hatch_ && !hatch_->empty()) {
        gc.hatch = hatch_;
        gc.hatchNumpy = hatchNumpy_;
        gc.hatchColor = hatchcolor();
        gc.hatchLinewidth = hatchLinewidth_;
        gc.hatchLinewidthInt = hatchLinewidthInt_;
    }
    gc.faceAlphaInt = faceAlphaInt_;
    gc.faceNumpy = faceNumpy_;
    std::optional<PathEffectRenderer> effects;
    Renderer& drawn = throughEffects(pathEffects, renderer, effects);
    // (_has_dashed_edge goes by the patch's own style, which update_from does not copy: a legend's handle has no gaps)
    if (lw > 0 && gapcolor_ && linestyle_ != "solid" && dashes_.second && !dashes_.second->empty()) {  // the gaps of a dashed edge first
        const auto [offset, gaps] = inverseDashes(dashes_.first, *dashes_.second);
        gc.setForeground(std::vector<double>(gapcolor_->begin(), gapcolor_->end()));
        if (const char* problem = gc.setDashes(offset, gaps)) renderer.unsupported(problem);
        for (const auto& a : args) drawn.drawPath(gc, a.path, a.transform, a.face);
        gc.setForeground(std::vector<double>(edgecolor_.begin(), edgecolor_.end()));
    }
    if (const char* problem = lw > 0 ? gc.setDashes(dashes_.first, dashes_.second) : gc.setDashes(0, std::nullopt))
        renderer.unsupported(problem);
    for (const auto& a : args) drawn.drawPath(gc, a.path, a.transform, a.face);
    renderer.closeGroup("patch");
}

bool Patch::containsPoint(double x, double y) const {
    const double radius = edgecolor_[3] == 0 ? 0 : linewidth_;
    const auto full = fullTransform();
    const Path p = transformPathNonAffine(path(), *full);
    const auto m = full->matrix();
    agg::trans_affine trans(m.sx, m.shy, m.shx, m.sy, m.tx, m.ty);
    // the subpaths: split before each MOVETO but the first
    std::vector<std::size_t> starts{0};
    if (p.codes)
        for (std::size_t k = 1; k < p.size(); ++k)
            if ((*p.codes)[k] == MOVETO) starts.push_back(k);
    starts.push_back(p.size());
    for (std::size_t s = 0; s + 1 < starts.size(); ++s) {
        Path sub = p;
        if (starts.size() > 2) {
            std::vector<double> v(p.vertices->begin() + std::ptrdiff_t(2 * starts[s]), p.vertices->begin() + std::ptrdiff_t(2 * starts[s + 1]));
            std::vector<unsigned char> codes(p.codes->begin() + std::ptrdiff_t(starts[s]), p.codes->begin() + std::ptrdiff_t(starts[s + 1]));
            sub = Path::make(std::move(v), std::move(codes), rc_);
        }
        mpl::PathIterator it(sub.vertices, sub.codes, sub.shouldSimplify, sub.simplifyThreshold);
        if (mpl::point_in_path(x, y, radius, it, trans)) return true;
    }
    return false;
}

transforms::Bbox Patch::windowExtent() const {
    // Path.get_extents(transform): the path through the transform, then the ends of its segments (the
    // MOVETO and LINETO vertices of a path of straight lines; of curves, iter_bezier's extrema too)
    const Path p = path();
    const auto t = fullTransform();
    std::vector<std::array<double, 2>> xys;
    const bool curved = p.codes && std::any_of(p.codes->begin(), p.codes->end(),
                                               [](unsigned char c) { return c == CURVE3 || c == CURVE4; });
    if (curved) {
        Path q = p;
        std::vector<double> v = *p.vertices;
        for (std::size_t k = 0; k + 1 < v.size(); k += 2) {
            const auto r = t->transform(v[k], v[k + 1]);
            v[k] = r[0], v[k + 1] = r[1];
        }
        q.vertices = std::make_shared<std::vector<double>>(std::move(v));
        xys = bezierEnds(q);
        // np.concatenate of no curves at all (every vertex NaN: a wedge on a logit axis left of 0)
        if (xys.empty()) support::noteRaised("need at least one array to concatenate");
    } else {
        for (std::size_t k = 0; k < p.size(); ++k)
            if (!p.codes || (*p.codes)[k] == MOVETO || (*p.codes)[k] == LINETO)
                xys.push_back(t->transform((*p.vertices)[2 * k], (*p.vertices)[2 * k + 1]));
    }
    const double inf = std::numeric_limits<double>::infinity();
    std::array<double, 4> box{inf, inf, -inf, -inf};
    bool any = false;
    for (const auto& q : xys) {
        // xys.min(axis=0), xys.max(axis=0): NaN wins
        for (int d = 0; d < 2; ++d) {
            if (!any || std::isnan(q[d]) || q[d] < box[d]) box[d] = std::isnan(box[d]) ? box[d] : q[d];
            if (!any || std::isnan(q[d]) || q[d] > box[2 + d]) box[2 + d] = std::isnan(box[2 + d]) ? box[2 + d] : q[d];
        }
        any = true;
    }
    return transforms::Bbox(box);
}

Shadow::Shadow(const rc::Params& rc, const Patch& patch, double ox, double oy, double shade)
    : Patch(rc), patch_(patch), ox_(ox), oy_(oy) {
    // update_from(patch): the Artist part (transform, visibility, clip) and the Patch part
    updateFrom(patch);
    transform = patch.transform;
    transformSet = patch.transformSet;
    label = patch.label;
    sketch = patch.sketch;
    visible = patch.visible;
    clipOn = patch.clipOn;
    clipBox = patch.clipBox;
    clipPath = patch.clipPath;
    // (1 - shade) * to_rgb(patch.get_facecolor()) as face and edge, then alpha 0.5
    const colors::Rgba f = patch.facecolorRgba();
    const double k = 1 - shade;
    const colors::Spec color = std::vector<double>{k * f[0], k * f[1], k * f[2]};
    setFacecolor(color);
    setEdgecolor(color);
    setAlpha(0.5);
    zorder = std::nextafter(patch.zorder, -std::numeric_limits<double>::infinity());
}

transforms::TransformPtr Shadow::patchTransform() const {
    auto shift = std::make_shared<transforms::Affine2D>();
    shift->translate(oxPixels_, oyPixels_);
    return transforms::compose(patch_.patchTransform(), shift);
}

void Shadow::draw(Renderer& renderer) {
    oxPixels_ = renderer.pointsToPixels(ox_);
    oyPixels_ = renderer.pointsToPixels(oy_);
    Patch::draw(renderer);
}

Rectangle::Rectangle(const rc::Params& rc, double x, double y, double w, double h, double a)
    : Patch(rc), x0(x), y0(y), width(w), height(h), angle(a) {}

transforms::TransformPtr Rectangle::patchTransform() const {
    // BboxTransformTo(bbox) + Affine2D() rotating about rotation_point 'xy' (the aspect ratio
    // correction is 1 outside of RectangleSelector).
    auto bbox = transforms::Bbox::fromExtents(x0, y0, x0 + width, y0 + height);
    const auto p = bbox->points();
    double rx = p[0], ry = p[1];
    if (aboutCenter) rx = p[0] + (p[2] - p[0]) / 2., ry = p[1] + (p[3] - p[1]) / 2.;
    if (about) rx = (*about)[0], ry = (*about)[1];
    auto rotation = std::make_shared<transforms::Affine2D>();
    rotation->translate(-rx, -ry);
    rotation->scale(1, 1.0);
    rotation->rotateDeg(angle);
    rotation->scale(1, 1 / 1.0);
    rotation->translate(rx, ry);
    return transforms::compose(std::make_shared<transforms::BboxTransformTo>(bbox), rotation);
}

Polygon::Polygon(const rc::Params& rc, std::vector<double> xy, std::optional<bool> closed) : Patch(rc), closed_(closed) {
    setXY(std::move(xy));
}

void Polygon::setClosed(bool closed) {
    if (closed_ && *closed_ == closed) return;  // (None equals neither)
    closed_ = closed;
    setXY(xy());
}

void Polygon::setXY(std::vector<double> xy) {
    const std::size_t n = xy.size() / 2;
    const bool closed = closed_.value_or(false);
    const bool firstIsLast = n > 0 && xy[0] == xy[2 * n - 2] && xy[1] == xy[2 * n - 1];  // (NaN never is)
    if (closed) {
        // (xy[0] != xy[-1]).any(): the first vertex again, to be the CLOSEPOLY's
        if (n == 1 || (n > 1 && !firstIsLast)) xy.insert(xy.end(), {xy[0], xy[1]});
    } else if (n > 2 && firstIsLast) {
        xy.resize(xy.size() - 2);
    }
    path_ = Path::make(std::move(xy), {}, rc_, closed);
}

bool stepPatchPath(const std::vector<double>& values, const std::vector<double>& edges, const StepBaseline& baseline,
                   bool vertical, const rc::Params& rc, Path* out, std::string* error) {
    if (std::isnan(support::npSum(edges))) return *error = "Nan values in \"edges\" are disallowed", false;
    if (edges.size() != values.size() + 1)
        return *error = "Size mismatch between \"values\" and \"edges\". Expected `len(values) + 1 == len(edges)`, but `len(values) = " +
                        std::to_string(values.size()) + "` and `len(edges) = " + std::to_string(edges.size()) + "`.",
               false;
    const bool array = baseline.kind == StepBaseline::Array;
    if (array && baseline.values.size() != values.size())
        return *error = "operands could not be broadcast together with shapes (" + std::to_string(values.size()) + ",) (" +
                        std::to_string(baseline.values.size()) + ",)",
               false;
    const auto base = [&](std::size_t i) { return baseline.values[array ? i : 0]; };
    std::vector<double> vertices;
    std::vector<unsigned char> codes;
    // cbook.contiguous_regions(~nan_mask): the runs [i0, i1) of steps to draw
    std::size_t i = 0;
    while (i < values.size()) {
        const auto bad = [&](std::size_t k) { return std::isnan(values[k]) || (baseline.kind != StepBaseline::None && std::isnan(base(k))); };
        if (bad(i)) {
            ++i;
            continue;
        }
        const std::size_t i0 = i;
        while (i < values.size() && !bad(i)) ++i;
        const std::size_t i1 = i;
        std::vector<double> x, y;
        for (std::size_t k = i0; k <= i1; ++k) x.push_back(edges[k]), x.push_back(edges[k]);  // np.repeat
        for (std::size_t k = i0; k < i1; ++k) y.push_back(values[k]), y.push_back(values[k]);
        if (baseline.kind == StepBaseline::None) {
            y.insert(y.begin(), y.front());
            y.push_back(y[y.size() - 1]);
        } else if (!array) {
            y.insert(y.begin(), base(0));
            y.push_back(base(0));
        } else {
            std::vector<double> b;  // np.repeat(baseline[i0:i1], 2)[::-1]
            for (std::size_t k = i1; k-- > i0;) b.push_back(base(k)), b.push_back(base(k));
            const std::vector<double> back(x.rbegin(), x.rend());
            x.insert(x.end(), back.begin(), back.end());
            std::vector<double> yy{b.back()};
            yy.insert(yy.end(), y.begin(), y.end());
            yy.push_back(b.front());
            yy.push_back(b.front());
            yy.insert(yy.end(), b.begin(), b.end());
            yy.push_back(b.back());
            y = yy;
        }
        for (std::size_t k = 0; k < x.size(); ++k) {
            vertices.push_back(vertical ? x[k] : y[k]);
            vertices.push_back(vertical ? y[k] : x[k]);
            codes.push_back(k == 0 ? MOVETO : LINETO);
        }
    }
    *out = Path::make(vertices, codes, rc);
    if (!out->codes) out->codes = std::make_shared<const std::vector<unsigned char>>();  // (an empty array, not None)
    return true;
}

Wedge::Wedge(const rc::Params& rc, double x, double y, double radius, double t1, double t2, std::optional<double> w)
    : Patch(rc), cx(x), cy(y), r(radius), theta1(t1), theta2(t2), width(w) {
    std::vector<double> v;
    std::vector<unsigned char> codes;
    pathData(cx, cy, r, theta1, theta2, width, &v, &codes);
    path_ = Path::make(std::move(v), std::move(codes), rc);
}

void Wedge::set(double x, double y, double radius, double t1, double t2, std::optional<double> w) {
    cx = x, cy = y, r = radius, theta1 = t1, theta2 = t2, width = w;
    std::vector<double> v;
    std::vector<unsigned char> codes;
    pathData(cx, cy, r, theta1, theta2, width, &v, &codes);
    path_ = Path::make(std::move(v), std::move(codes), rc_);
}

void Wedge::pathData(double cx, double cy, double r, double theta1, double theta2, std::optional<double> width,
                     std::vector<double>* vertices, std::vector<unsigned char>* pathCodes) {
    // _recompute_path: the outer arc, then the inner one reversed (an annulus) or the centre, and back
    const bool full = std::fabs((theta2 - theta1) - 360) <= 1e-12;
    std::vector<double> arc;
    std::vector<unsigned char> arcCodes;
    if (full)
        Path::arcData(0, 360, &arc, &arcCodes);
    else
        Path::arcData(theta1, theta2, &arc, &arcCodes);
    const unsigned char connector = full ? MOVETO : LINETO;
    std::vector<double> v = arc;
    std::vector<unsigned char> codes = arcCodes;
    if (width) {
        // arc.vertices[::-1] * (r - width) / r
        for (std::size_t k = arc.size(); k >= 2; k -= 2) v.insert(v.end(), {arc[k - 2] * (r - *width) / r, arc[k - 1] * (r - *width) / r});
        v.insert(v.end(), {0, 0});
        codes.push_back(connector);
        codes.insert(codes.end(), arcCodes.begin() + 1, arcCodes.end());
        codes.push_back(CLOSEPOLY);
    } else {
        v.insert(v.end(), {0, 0, 0, 0});
        codes.push_back(connector);
        codes.push_back(CLOSEPOLY);
    }
    for (std::size_t k = 0; k + 1 < v.size(); k += 2) v[k] = v[k] * r + cx, v[k + 1] = v[k + 1] * r + cy;  // v * r + center
    *vertices = std::move(v);
    *pathCodes = std::move(codes);
}

}  // namespace calculate_plot::engine
