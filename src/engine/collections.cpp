// Derived from Matplotlib 3.11.2: lib/matplotlib/collections.py (Collection and its
// subclasses).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/collections.hpp"

#include "engine/artist3d.hpp"

#include "engine/path_effects.hpp"

#include "engine/axes.hpp"
#include "support/histogram.hpp"

#include "engine/figure.hpp"
#include "engine/patches.hpp"
#include "rc/rc_params.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <tuple>

namespace calculate_plot::engine {

ColorArg ColorArg::of(colors::Spec c) {
    ColorArg a;
    if (const auto* s = std::get_if<std::string>(&c)) {
        std::string lower = *s;
        for (char& ch : lower) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        if (lower == "none") return a.kind = None, a;
        if (lower == "face") return a.kind = Face, a;
    }
    a.kind = Colors;
    a.colors.push_back(std::move(c));
    return a;
}

Collection::Collection(const rc::Params& rc, CollectionDefaults defaults) : Artist(rc), defaults_(std::move(defaults)) {
    pathEffects.clear();  // (Collection's own None, not the rcParams')
    zorder = defaults_.zorder;
    hatchLinewidth = rc.number("hatch.linewidth");
    setFacecolor(ColorArg{});
    setEdgecolor(ColorArg{});
    setHatchcolor(ColorArg{});
    setLinewidths({});
    antialiaseds_ = {rc.boolean(defaults_.antialiasedKey)};
    offsetTransform = std::make_shared<transforms::IdentityTransform>();
}

std::vector<colors::Rgba> Collection::toRgbaArray(const ColorArg& c) const {
    if (c.kind == ColorArg::None) return {};
    std::vector<colors::Rgba> out;
    // an alpha for each element: one colour is given to all of them. (Other counts that differ: see updateScalarMappable.)
    if (!alphas.empty() && c.colors.size() == 1) {
        for (const double a : alphas) out.push_back(*colors::toRgba(c.colors[0], a, rc_, nullptr));
        return out;
    }
    for (std::size_t i = 0; i < c.colors.size(); ++i)
        out.push_back(*colors::toRgba(c.colors[i], alphas.empty() ? alpha : alphas[i % alphas.size()], rc_, nullptr));
    return out;
}

void Collection::setFacecolor(const ColorArg& c) {
    originalFacecolor_ = c;
    applyFacecolor();
}

void Collection::applyFacecolor() {
    ColorArg c = originalFacecolor_;
    if (c.kind == ColorArg::Default)  // _get_default_facecolor
        c = defaults_.facecolorKey.empty() ? ColorArg::of(std::string("none")) : ColorArg::of(rc_.text(defaults_.facecolorKey));
    facecolors_ = toRgbaArray(c);
}

void Collection::setEdgecolor(const ColorArg& c) {
    originalEdgecolor_ = c;
    applyEdgecolor();
}

void Collection::setHatchcolor(const ColorArg& c) {
    originalHatchcolor_ = c;
    applyHatchcolor();
}

void Collection::applyEdgecolor() {
    ColorArg c = originalEdgecolor_;
    if (c.kind == ColorArg::Default) {
        // the default edge colour when edges are forced or the face is 'none', else no edge
        if (rc_.boolean("patch.force_edgecolor") || defaults_.edgeDefault || originalFacecolor_.kind == ColorArg::None)
            c = ColorArg::of(rc_.text(defaults_.edgecolorKey));
        else
            c.kind = ColorArg::None;
    }
    edgeIsFace_ = c.kind == ColorArg::Face;
    edgecolors_ = edgeIsFace_ ? std::vector<colors::Rgba>{} : toRgbaArray(c);
}

std::vector<colors::Rgba> Collection::edgecolors() const { return edgeIsFace_ ? facecolors_ : edgecolors_; }

void Collection::setLinewidths(std::vector<double> lw) {
    if (lw.empty()) lw = {rc_.number(defaults_.linewidthKey)};  // _get_default_linewidth
    unscaledLinewidths_ = lw;
    broadcastLinestyles();
}

bool Collection::setLinestyles(const std::vector<std::string>& styles) {
    std::vector<Dashes> patterns;
    for (const std::string& st : styles) {
        const auto pattern = namedDashes(st, rc_);
        if (!pattern) return false;
        patterns.push_back(*pattern);
    }
    setDashPatterns(std::move(patterns));
    return true;
}

std::optional<Collection::Dashes> Collection::namedDashes(const std::string& style, const rc::Params& rc) {
    std::string named = style == "-" ? "solid" : style == "--" ? "dashed" : style == "-." ? "dashdot" : style == ":" ? "dotted" : style;
    if (named == "None" || named == "none" || named.empty() || named == " ") named = "solid";  // (undashed, still drawn)
    if (named != "solid" && named != "dashed" && named != "dashdot" && named != "dotted") return std::nullopt;
    return dashPattern(named, rc);  // mlines._get_dash_patterns
}

void Collection::setDashPatterns(std::vector<Dashes> patterns) {
    unscaledLinestyles_ = std::move(patterns);
    broadcastLinestyles();
}

void Collection::broadcastLinestyles() {
    // _bcast_lwls: both lists repeated to a common length, the dashes scaled by the widths; in the
    // classic style they stay as they are
    std::vector<double> widths = unscaledLinewidths_;
    auto dashes = unscaledLinestyles_;
    if (rc_.boolean("_internal.classic_mode")) {
        linewidths_ = widths;
        linestyles_ = dashes;
        return;
    }
    if (dashes.size() != widths.size()) {
        std::size_t a = dashes.size(), b = widths.size(), g = a;
        for (std::size_t r = b; r;) std::tie(g, r) = std::make_pair(r, g % r);  // gcd
        std::vector<double> w2;
        for (std::size_t k = 0; k < a / g; ++k) w2.insert(w2.end(), widths.begin(), widths.end());
        decltype(dashes) d2;
        for (std::size_t k = 0; k < b / g; ++k) d2.insert(d2.end(), dashes.begin(), dashes.end());
        widths = w2, dashes = d2;
    }
    linewidths_ = widths;
    linestyles_.clear();
    for (std::size_t k = 0; k < dashes.size(); ++k) linestyles_.push_back(scaleDashes(dashes[k], widths[k], rc_));
}

void Collection::setAlphas(std::vector<double> a) {
    setAlpha(std::nullopt);
    alphas = std::move(a);
    applyFacecolor();
    if (alphaOfFaces) return;
    applyEdgecolor();
    applyHatchcolor();
}

void Collection::setAlpha(std::optional<double> a) {
    alpha = a;
    alphas.clear();
    applyFacecolor();
    if (alphaOfFaces) return;
    applyEdgecolor();
    applyHatchcolor();
}

namespace {

// Bbox.update_from_data_xy on a null box: the finite points, and the least positive of each coordinate
Collection::DataLim boxOf(const std::vector<std::array<double, 2>>& points) {
    const double inf = std::numeric_limits<double>::infinity();
    Collection::DataLim d{{inf, inf, -inf, -inf}, {inf, inf}};
    for (const auto& p : points) {
        if (!std::isfinite(p[0]) || !std::isfinite(p[1])) continue;
        d.points[0] = std::min(d.points[0], p[0]), d.points[2] = std::max(d.points[2], p[0]);
        d.points[1] = std::min(d.points[1], p[1]), d.points[3] = std::max(d.points[3], p[1]);
        if (p[0] > 0) d.minpos[0] = std::min(d.minpos[0], p[0]);
        if (p[1] > 0) d.minpos[1] = std::min(d.minpos[1], p[1]);
    }
    return d;
}

}  // namespace

Collection::DataLim Collection::offsetsLim(const transforms::TransformPtr& transData) const {
    if (noOffsets) return boxOf({});
    const auto t = transforms::subtract(offsetTransform, transData);
    std::vector<std::array<double, 2>> points = offsets;
    if (!t->isIdentity())
        for (auto& o : points) o = t->transform(o[0], o[1]);
    return boxOf(points);
}

Collection::DataLim Collection::dataLim(const transforms::TransformPtr& transData) const {
    if (!(offsetTransform->isIdentity() || offsetTransform->containsBranch(*transData)) || paths.empty()) return boxOf({});
    const auto separately = transforms::containsBranchSeparately(transform, transData);
    if (!separately[0] && !separately[1]) return offsetsLim(transData);
    // path.get_path_collection_extents(transform.get_affine() - transData, ...): the paths through the non-affine part
    // of their transform, brought back to data coordinates. On linear scales that is the identity; on a log scale the
    // vertices go to the scale's space and come back, which changes their last bits and leaves what is not positive at 0.
    const auto dataTrf = transforms::subtract(std::make_shared<transforms::Affine2D>(transform->matrix()), transData);
    std::vector<Path> shown;
    for (const Path& p : paths) shown.push_back(transformPathNonAffine(transformPathNonAffine(p, *transform), *dataTrf));
    const transforms::Matrix offsetAffine = offsetTransform->matrix();
    std::vector<std::array<double, 2>> points;
    const std::size_t n = std::max(shown.size(), offsets.size()), sized = std::min(transforms.size(), n);
    for (std::size_t i = 0; i < n; ++i) {
        const Path& p = shown[i % shown.size()];
        transforms::Matrix m = sized ? transforms[i % sized] : dataTrf->matrix();
        if (!offsets.empty()) {
            auto o = offsets[i % offsets.size()];
            o = offsetTransform->transformNonAffine(o[0], o[1]);
            o = transforms::apply(offsetAffine, o[0], o[1]);
            m.tx += o[0], m.ty += o[1];
        }
        const auto& v = *p.vertices;
        for (std::size_t k = 0; k + 1 < v.size(); k += 2)
            if (!p.codes || (*p.codes)[k / 2] != CLOSEPOLY)  // (update_path_extents skips end_poly)
                points.push_back(transforms::apply(m, v[k], v[k + 1]));
    }
    return boxOf(points);
}

void Collection::setSizes(const std::vector<double>& sizes, double dpi) {
    sized_ = true;
    sizes_ = sizes;
    transforms.clear();
    for (double s : sizes) {
        const double scale = std::sqrt(s) * dpi / 72.0 * sizeFactor_;
        transforms.push_back(transforms::Matrix{scale, 0.0, 0.0, 0.0, scale, 0.0});
    }
}

void Collection::beforeDraw() {
    if (sized_) setSizes(std::vector<double>(sizes_), figure->dpi);
}

void Collection::draw(Renderer& renderer) {
    if (!visible) return;
    renderer.openGroup(groupName, gid);
    if (offsets.empty()) {
        renderer.closeGroup(groupName);
        return;
    }
    beforeDraw();
    std::string problem;
    if (!updateScalarMappable(&problem)) {
        renderer.unsupported(problem);
        renderer.closeGroup(groupName);
        return;
    }
    // _prepare_points: non-affine parts of the transforms apply to the paths and offsets here
    const transforms::Matrix master = transform->matrix();
    std::vector<Path> drawPaths = paths;
    if (!transform->isAffine())
        for (auto& p : drawPaths) p = transformPathNonAffine(p, *transform);
    transforms::Matrix offsetTrf = offsetTransform->matrix();
    std::vector<std::array<double, 2>> offs = offsets;
    // (_prepare_points makes one of any offsets when an axis has units)
    const bool masked = maskedOffsets || (axes && (axes->xaxis->hasUnits() || axes->yaxis->hasUnits()));
    if (!offsetTransform->isAffine())
        for (auto& o : offs) {
            // Of a masked array, what NumPy masks on the way (the logarithm of a non-positive number, whose
            // mask outlives the -1000 written over it, say) becomes NaN with filled(np.nan)
            o = masked ? offsetTransform->transformNonAffineMasked(o[0], o[1])
                              : offsetTransform->transformNonAffine(o[0], o[1]);
        }
    GC gc = renderer.newGc();
    setGcClip(gc);
    gc.snap = drawnSnap(renderer);
    if (hatch && !hatch->empty()) {
        gc.hatch = hatch;
        gc.hatchNumpy = hatchNumpy;
        gc.hatchLinewidth = hatchLinewidth;
        gc.hatchLinewidthInt = hatchLinewidthInt;
    }
    if (sketch) gc.setSketch((*sketch)[0], (*sketch)[1], (*sketch)[2]);
    if (joinstyle) gc.joinstyle = *joinstyle;  // (only when set: the GC's own default otherwise)
    if (capstyle) gc.capstyle = *capstyle;
    std::optional<PathEffectRenderer> effects;
    Renderer& drawn = throughEffects(pathEffects, renderer, effects);
    std::vector<colors::Rgba> faces = facecolors(), edges = edgecolors();
    if (in3d) in3d->shade(*this, &faces, &edges);
    bool single = false;
    transforms::Matrix combined = master;
    bool solid = true;
    for (const auto& ls : linestyles_) solid = solid && !ls.second;
    if (drawPaths.size() == 1 && transforms.size() <= 1 && faces.size() == 1 && edges.size() == 1 &&
        linewidths_.size() == 1 && solid && antialiaseds_.size() == 1 && urls.size() == 1 && !hatch) {
        // Affine2D(trans[0]) + transform
        if (!transforms.empty()) combined = transform->isIdentity() ? transforms[0] : transforms::dot(master, transforms[0]);
        // Path.get_extents(combined_transform) against the figure's box. Of a path of straight
        // lines the extents are those of its MOVETO and LINETO vertices; of one with curves they lie
        // within the hull of its control points, which settles it when the hull fits.
        const auto& v = *drawPaths[0].vertices;
        const auto* codes = drawPaths[0].codes.get();
        bool curved = false;
        if (codes)
            for (unsigned char c : *codes) curved = curved || c == CURVE3 || c == CURVE4;
        double x0 = std::numeric_limits<double>::infinity(), x1 = -x0, y0 = x0, y1 = -x0;
        bool finite = false, notFinite = false;
        for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
            if (codes && !curved && (*codes)[i / 2] != MOVETO && (*codes)[i / 2] != LINETO) continue;
            const auto p = transforms::apply(combined, v[i], v[i + 1]);
            if (!std::isfinite(p[0]) || !std::isfinite(p[1])) {
                notFinite = true;
                continue;
            }
            finite = true;
            x0 = std::min(x0, p[0]), x1 = std::max(x1, p[0]), y0 = std::min(y0, p[1]), y1 = std::max(y1, p[1]);
        }
        const auto fb = figure->root().bbox->points();
        // A transform that is not finite (a size that is negative, nan or infinite): the extents of
        // straight lines are then nan, and no comparison holds; of a path with curves nothing is left
        // to take them from, and matplotlib breaks.
        if (curved && !finite) renderer.unsupported("need at least one array to concatenate");
        else if (!curved && notFinite) single = false;
        else if (x1 - x0 < fb[2] - fb[0] && y1 - y0 < fb[3] - fb[1]) single = true;
        else if (curved) {
            Path shown = drawPaths[0];
            std::vector<double> moved = v;
            for (std::size_t i = 0; i + 1 < moved.size(); i += 2) {
                const auto p = transforms::apply(combined, v[i], v[i + 1]);
                moved[i] = p[0], moved[i + 1] = p[1];
            }
            shown.vertices = std::make_shared<const std::vector<double>>(std::move(moved));
            const DataLim e = boxOf(bezierEnds(shown));
            single = e.points[2] - e.points[0] < fb[2] - fb[0] && e.points[3] - e.points[1] < fb[3] - fb[1];
        }
    }
    if (single) {
        gc.setForeground(std::vector<double>(edges[0].begin(), edges[0].end()));
        gc.linewidth = linewidths_[0];
        gc.setDashes(linestyles_[0].first, linestyles_[0].second);  // (solid: one path is drawn alone only then)
        gc.antialiased = antialiaseds_[0];
        gc.url = urls[0];
        std::vector<double> xy;
        for (const auto& o : offs) xy.push_back(o[0]), xy.push_back(o[1]);
        gc.faceNumpy = true;  // (tuple(facecolors[0]))
        drawn.drawMarkers(gc, drawPaths[0], combined, Path::make(std::move(xy), {}, rc_), offsetTrf,
                             std::vector<double>(faces[0].begin(), faces[0].end()));
    } else {
        PathCollectionArgs a;
        a.master = master;
        a.transforms = transforms;
        a.offsets = offs;
        a.offsetTrans = offsetTrf;
        a.facecolors = faces;
        a.edgecolors = edges;
        a.hatchcolors = in3d && hatchIsEdge_ && !edges.empty() ? edges : hatchcolors();
        a.linewidths = linewidths_;
        a.dashes = linestyles_;
        a.antialiaseds = antialiaseds_;
        a.urls = urls;
        drawn.drawPathCollection(gc, a);  // the probe for the hatchcolors argument (no paths)
        if (gapcolor_ && !drawPaths.empty() && !linestyles_.empty()) {
            // _get_inverse_paths_linestyles: each path with the dashes of its gaps; one that is not a number for a solid line
            PathCollectionArgs gaps = a;
            gaps.facecolors = {colors::Rgba{0, 0, 0, 0}};
            gaps.edgecolors.clear(), gaps.dashes.clear();
            for (const auto& spec : *gapcolor_) gaps.edgecolors.push_back(*colors::toRgba(spec, alpha, rc_, nullptr));
            for (std::size_t i = 0; i < drawPaths.size(); ++i) {
                const Dashes& ls = linestyles_[i % linestyles_.size()];
                const bool solidLine = !ls.second || ls.second->empty();
                const double nan = std::numeric_limits<double>::quiet_NaN();
                gaps.paths.push_back(solidLine ? Path::make({nan, nan}, {}, rc_) : drawPaths[i]);
                gaps.dashes.push_back(solidLine ? ls : inverseDashes(ls.first, *ls.second));
            }
            drawn.drawPathCollection(gc, gaps);
        }
        a.paths = drawPaths;
        drawn.drawPathCollection(gc, a);
    }
    renderer.closeGroup(groupName);
}

void Collection::applyHatchcolor() {
    // _set_hatchcolor: the colour given (set_color), else hatch.color; 'edge' is kept as such (a colour takes the
    // collection's alpha; 'none' is no colour)
    ColorArg h = originalHatchcolor_;
    hatchIsEdge_ = false;
    if (h.kind == ColorArg::Default) {
        const std::string named = rc_.text("hatch.color");
        hatchIsEdge_ = named == "edge";
        if (!hatchIsEdge_) h = ColorArg::of(named);
    }
    if (!hatchIsEdge_) hatchcolors_ = toRgbaArray(h);
}

std::vector<colors::Rgba> Collection::hatchcolors() const {
    // get_hatchcolor(): 'edge' follows the edges, or the kind's default edge colour without them
    if (!hatchIsEdge_) return hatchcolors_;
    const auto edges = edgecolors();
    if (edges.empty()) return toRgbaArray(ColorArg::of(rc_.text(defaults_.edgecolorKey)));
    return edges;
}

void Collection::updateFrom(const Collection& o) {
    transform = o.transform;
    transformSet = o.transformSet;
    pathEffects = o.pathEffects;
    visible = o.visible;
    alpha = o.alpha;
    alphas = o.alphas;
    clipBox = o.clipBox;
    clipOn = o.clipOn;
    clipPath = o.clipPath;
    label = o.label;
    sketch = o.sketch;
    antialiaseds_ = o.antialiaseds_;
    originalEdgecolor_ = o.originalEdgecolor_;
    edgecolors_ = o.edgecolors_;
    edgeIsFace_ = o.edgeIsFace_;
    originalFacecolor_ = o.originalFacecolor_;
    facecolors_ = o.facecolors_;
    linewidths_ = o.linewidths_;
    unscaledLinewidths_ = o.unscaledLinewidths_;
    linestyles_ = o.linestyles_;
    unscaledLinestyles_ = o.unscaledLinestyles_;
    array = o.array;
    norm = o.norm;
    cmap = o.cmap;
    hatch = o.hatch;
    hatchcolors_ = o.hatchcolors_;
    hatchIsEdge_ = o.hatchIsEdge_;
}

bool Collection::updateScalarMappable(std::string* error) {
    // _set_mappable_flags: faces are mapped unless 'none'; edges when they are 'face', or when the
    // face is 'none' and no edge colour was given
    bool faceMapped = false, edgeMapped = false;
    if (array || rgbChannels) {
        if (originalFacecolor_.kind != ColorArg::None) {
            faceMapped = true;
            if (originalEdgecolor_.kind == ColorArg::Face) edgeMapped = true;
        } else if (originalEdgecolor_.kind == ColorArg::Default) {
            edgeMapped = true;
        }
    }
    std::vector<colors::Rgba> mapped;
    if (!alphas.empty()) {
        for (const ColorArg* c : {&originalFacecolor_, &originalEdgecolor_})
            if (c->colors.size() > 1 && c->colors.size() != alphas.size())
                return *error = "The number of colors must match the number of alpha values if there are more than one of each.", false;
        if (rgbChannels || (array && array->data.size() != alphas.size()))
            return *error = "the alpha array must have a value for each of the data", false;
    }
    if (!alphas.empty() && array) {
        colors::MaskedArray normed;
        if (!(*norm)(*array, &normed, error) || !(*cmap)(normed, &alphas, false, &mapped, error)) return false;
    } else if (rgbChannels) {
        // Colorizer._pass_image_data(x, alpha): RGB gets the alpha (1 without one); RGBA keeps its own; NaN
        // anywhere makes the cell transparent black; floats must lie in [0, 1]; uint8 is divided by 255 in float32
        for (colors::Rgba c : rgbData) {
            if (rgbChannels == 3) c[3] = rgbBytes ? std::trunc(alpha.value_or(1) * 255) : alpha.value_or(1);
            if (!rgbBytes) {
                bool nan = false;
                for (int k = 0; k < rgbChannels; ++k) nan = nan || std::isnan(c[std::size_t(k)]);
                if (nan) c = colors::Rgba{0, 0, 0, 0};
                for (double v : c)
                    if (v > 1 || v < 0) return *error = "Floating point image RGB values must be in the [0,1] range", false;
            } else {
                for (double& v : c) v = double(float(float(v) / 255.0f));
            }
            mapped.push_back(c);
        }
    } else if (array && !array->data.empty() && !colors::mapColors(*array, *norm, *cmap, alpha, &mapped, error)) {
        return false;
    }
    if (faceMapped) facecolors_ = mapped;
    else applyFacecolor();
    if (edgeMapped) {
        edgecolors_ = mapped;
        edgeIsFace_ = false;
    } else if (!alphaOfFaces) {
        applyEdgecolor();
    }
    return true;
}

PolyCollection::PolyCollection(const rc::Params& rc, const std::vector<std::vector<std::array<double, 2>>>& verts, bool closed)
    : Collection(rc) {
    groupName = "PolyCollection";
    withoutOffsets();
    setVerts(verts, closed);
}

void PolyCollection::setVerts(const std::vector<std::vector<std::array<double, 2>>>& verts, bool closed) {
    paths.clear();
    for (const auto& xy : verts) {
        std::vector<double> v;
        for (const auto& p : xy) v.push_back(p[0]), v.push_back(p[1]);
        const bool close = closed && !xy.empty();
        if (close) v.push_back(xy[0][0]), v.push_back(xy[0][1]);  // Path._create_closed: its first vertex again
        paths.push_back(Path::make(std::move(v), {}, rc_, close));
    }
}

FillBetweenPolyCollection::FillBetweenPolyCollection(const rc::Params& rc, const std::vector<double>& t,
                                                     const std::vector<double>& f1, const std::vector<double>& f2,
                                                     const std::vector<bool>& where, const std::string& step,
                                                     bool yDirection, bool interpolate)
    : PolyCollection(rc, makeVerts(t, f1, f2, where, step, yDirection, interpolate)), step_(step), yDirection_(yDirection), interpolate_(interpolate) {
    groupName = "FillBetweenPolyCollection";
    makeBox(t, f1, f2, where);
}

void FillBetweenPolyCollection::setData(const std::vector<double>& t, const std::vector<double>& f1, const std::vector<double>& f2,
                                        const std::vector<bool>& where) {
    setVerts(makeVerts(t, f1, f2, where, step_, yDirection_, interpolate_));
    makeBox(t, f1, f2, where);
}

Collection::DataLim FillBetweenPolyCollection::dataLim(const transforms::TransformPtr& transData) const {
    const auto t = transforms::subtract(transform, transData);
    if (t->isIdentity()) return bbox_;
    std::vector<std::array<double, 2>> points{{bbox_.points[0], bbox_.points[1]}, {bbox_.points[2], bbox_.points[3]}, bbox_.minpos};
    for (auto& p : points) p = t->transform(p[0], p[1]);
    return boxOf(points);
}

void FillBetweenPolyCollection::makeBox(const std::vector<double>& t, const std::vector<double>& f1, const std::vector<double>& f2,
                                        const std::vector<bool>& where) {
    // _make_verts' box: the points (t, f1) and (t, f2) where drawn, and their minpos
    std::vector<std::array<double, 2>> pts;
    for (std::size_t i = 0; i < t.size(); ++i)
        if (where[i]) pts.push_back({t[i], f1[i]});
    for (std::size_t i = 0; i < t.size(); ++i)
        if (where[i]) pts.push_back({t[i], f2[i]});
    if (yDirection_)  // _fix_pts_xy_order
        for (auto& p : pts) std::swap(p[0], p[1]);
    bbox_ = boxOf(pts);
}

std::vector<std::vector<std::array<double, 2>>> FillBetweenPolyCollection::makeVerts(const std::vector<double>& t,
                                                                                    const std::vector<double>& f1,
                                                                                    const std::vector<double>& f2,
                                                                                    const std::vector<bool>& where,
                                                                                    const std::string& step, bool yDirection,
                                                                                    bool interpolate) {
    std::vector<std::vector<std::array<double, 2>>> regions;
    // _get_interpolating_points(t, f1, f2, idx): where f1 - f2 is 0 between the points idx - 1 and idx
    // (np.interp of the two, ordered by argsort). t, f1 and f2 are masked where they are not finite: a
    // masked argument sorts as NaN, np.interp takes its data, and a masked difference holds f1's.
    const auto interpolatingPoint = [&](std::size_t idx) -> std::array<double, 2> {
        const std::size_t im1 = idx > 0 ? idx - 1 : 0, end = std::min(idx + 1, t.size());
        const auto masked = [](double v) { return !std::isfinite(v); };
        if (end - im1 == 2) {
            if (masked(f1[idx]) || masked(f2[idx])) return {t[im1], f1[im1]};
            if (masked(f1[im1]) || masked(f2[im1])) return {t[idx], f1[idx]};
        }
        const auto root = [&](double x, const std::vector<double>& xp, const std::vector<bool>& xpMasked,
                              const std::vector<double>& fp) {
            // xp.argsort() (MaskedArray: filled with NaN, which sorts last), then np.interp
            std::vector<std::size_t> order(xp.size());
            for (std::size_t k = 0; k < order.size(); ++k) order[k] = k;
            const auto key = [&](std::size_t k) { return xpMasked[k] ? std::nan("") : xp[k]; };
            std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
                const double ka = key(a), kb = key(b);
                return std::isnan(kb) ? !std::isnan(ka) : ka < kb;
            });
            std::vector<double> xs, fs;
            for (std::size_t k : order) xs.push_back(xp[k]), fs.push_back(fp[k]);
            return support::npInterp({x}, xs, fs)[0];
        };
        std::vector<double> tv, diff, f1v;
        std::vector<bool> tMasked, diffMasked;
        for (std::size_t k = im1; k < end; ++k) {
            const bool m = masked(f1[k]) || masked(f2[k]);
            tv.push_back(t[k]), f1v.push_back(f1[k]), diff.push_back(m ? f1[k] : f1[k] - f2[k]);
            tMasked.push_back(masked(t[k])), diffMasked.push_back(m);
        }
        const double rootT = root(0.0, diff, diffMasked, tv);
        return {rootT, root(rootT, tv, tMasked, f1v)};
    };
    // cbook.contiguous_regions(where), then _make_verts_for_region
    std::size_t i = 0;
    while (i < t.size()) {
        if (!where[i]) {
            ++i;
            continue;
        }
        std::size_t j = i;
        while (j < t.size() && where[j]) ++j;
        std::vector<double> ts(t.begin() + std::ptrdiff_t(i), t.begin() + std::ptrdiff_t(j));
        std::vector<double> f1s(f1.begin() + std::ptrdiff_t(i), f1.begin() + std::ptrdiff_t(j));
        std::vector<double> f2s(f2.begin() + std::ptrdiff_t(i), f2.begin() + std::ptrdiff_t(j));
        if (!step.empty()) {  // STEP_LOOKUP_MAP["steps-" + step](t, f1, f2)
            const std::size_t n = ts.size();
            std::vector<double> st, s1, s2;
            for (std::size_t k = 0; k < n; ++k) {
                if (step == "mid") {
                    // pts_to_midstep: x0, the midpoints twice each, the last x; each y twice
                    st.push_back(k == 0 ? ts[0] : (ts[k - 1] + ts[k]) / 2);
                    st.push_back(k + 1 == n ? ts[n - 1] : (ts[k] + ts[k + 1]) / 2);
                    s1.insert(s1.end(), {f1s[k], f1s[k]});
                    s2.insert(s2.end(), {f2s[k], f2s[k]});
                    continue;
                }
                st.push_back(ts[k]), s1.push_back(f1s[k]), s2.push_back(f2s[k]);
                if (k + 1 < n) {  // pts_to_prestep: the y step first; pts_to_poststep: the x step first
                    const bool pre = step == "pre";
                    st.push_back(pre ? ts[k] : ts[k + 1]);
                    s1.push_back(pre ? f1s[k + 1] : f1s[k]);
                    s2.push_back(pre ? f2s[k + 1] : f2s[k]);
                }
            }
            ts = std::move(st), f1s = std::move(s1), f2s = std::move(s2);
        }
        std::vector<std::array<double, 2>> pts;
        // start and end: where the curves cross, or (f2 down to its first and last points) on f2
        pts.push_back(interpolate ? interpolatingPoint(i) : std::array<double, 2>{ts.front(), f2s.front()});
        for (std::size_t k = 0; k < ts.size(); ++k) pts.push_back({ts[k], f1s[k]});
        pts.push_back(interpolate ? interpolatingPoint(j) : std::array<double, 2>{ts.back(), f2s.back()});
        for (std::size_t k = ts.size(); k-- > 0;) pts.push_back({ts[k], f2s[k]});
        if (yDirection)  // _fix_pts_xy_order
            for (auto& p : pts) std::swap(p[0], p[1]);
        regions.push_back(std::move(pts));
        i = j;
    }
    return regions;
}

LineCollection::LineCollection(const rc::Params& rc, const std::vector<std::vector<std::array<double, 2>>>& segments)
    : Collection(rc, CollectionDefaults{"", "lines.color", true, "lines.linewidth", "lines.antialiased", 2}) {
    groupName = "LineCollection";
    setFacecolor(ColorArg::of(std::string("none")));  // kwargs.setdefault('facecolors', 'none')
    withoutOffsets();
    setSegments(segments);
}

void LineCollection::setSegments(const std::vector<std::vector<std::array<double, 2>>>& segments) {
    paths.clear();
    for (const auto& seg : segments) {
        std::vector<double> v;
        for (const auto& p : seg) v.push_back(p[0]), v.push_back(p[1]);
        paths.push_back(Path::make(std::move(v), {}, rc_));
    }
}

std::vector<std::vector<std::array<double, 2>>> LineCollection::segments() const {
    std::vector<std::vector<std::array<double, 2>>> out;
    for (const Path& p : paths) {
        out.emplace_back();
        for (std::size_t i = 0; i + 1 < p.vertices->size(); i += 2) out.back().push_back({(*p.vertices)[i], (*p.vertices)[i + 1]});
    }
    return out;
}

EventCollection::EventCollection(const rc::Params& rc, const std::vector<double>& positions, bool horizontal, double lineoffset, double linelength)
    : LineCollection(rc, {}), horizontal_(horizontal), lineoffset_(lineoffset), linelength_(linelength) {
    groupName = "EventCollection";
    setPositions(positions);
}

std::vector<double> EventCollection::positions() const {
    std::vector<double> out;
    for (const auto& s : segments()) out.push_back(s[0][horizontal_ ? 0 : 1]);
    return out;
}

void EventCollection::setPositions(std::vector<double> positions) {
    std::sort(positions.begin(), positions.end(), [](double a, double b) { return !std::isnan(a) && (std::isnan(b) || a < b); });
    std::vector<std::vector<std::array<double, 2>>> lines;
    const double hi = lineoffset_ + linelength_ / 2, lo = lineoffset_ - linelength_ / 2;
    for (double p : positions) lines.push_back(horizontal_ ? std::vector<std::array<double, 2>>{{p, hi}, {p, lo}} : std::vector<std::array<double, 2>>{{hi, p}, {lo, p}});
    setSegments(lines);
}

void EventCollection::setHorizontal(bool horizontal) {
    if (horizontal == horizontal_) return;
    auto lines = segments();  // switch_orientation: x and y change places
    for (auto& line : lines)
        for (auto& p : line) std::swap(p[0], p[1]);
    setSegments(lines);
    horizontal_ = horizontal;
}

void EventCollection::setEnds(double offset, double length) {
    auto lines = segments();
    for (auto& line : lines) line[0][horizontal_ ? 1 : 0] = offset + length / 2., line[1][horizontal_ ? 1 : 0] = offset - length / 2.;
    setSegments(lines);
    lineoffset_ = offset, linelength_ = length;
}

void EventCollection::setLinelength(double length) {
    if (length != linelength_) setEnds(lineoffset_, length);
}

void EventCollection::setLineoffset(double offset) {
    if (offset != lineoffset_) setEnds(offset, linelength_);
}

PathCollection::PathCollection(const rc::Params& rc, std::vector<Path> p, const std::vector<double>& sizes) : Collection(rc) {
    groupName = "PathCollection";
    paths = std::move(p);
    setSizes(sizes);
}

RegularPolyCollection::RegularPolyCollection(const rc::Params& rc, Shape s, int n, double angle, const std::vector<double>& sizes)
    : Collection(rc), shape(s), sides(n), rotation(angle) {
    groupName = s == Shape::Polygon ? "RegularPolyCollection" : s == Shape::Star ? "StarPolygonCollection" : "AsteriskPolygonCollection";
    withoutOffsets();
    sizeFactor_ = std::pow(M_PI, -0.5);
    setSizes(sizes);
    paths = {s == Shape::Polygon ? shapes::regularPolygon(n, rc) : shapes::regularStar(n, s == Shape::Star ? 0.5 : 0.0, rc)};
}

void RegularPolyCollection::beforeDraw() {
    Collection::beforeDraw();
    for (auto& t : transforms) t = transforms::Affine2D(t).rotate(-rotation).matrix();
}

CircleCollection::CircleCollection(const rc::Params& rc, const std::vector<double>& sizes) : Collection(rc) {
    groupName = "CircleCollection";
    withoutOffsets();
    sizeFactor_ = std::pow(M_PI, -0.5);
    setSizes(sizes);
    paths = {shapes::circle(0, 0, 1, rc)};
}

EllipseCollection::EllipseCollection(const rc::Params& rc, std::string units) : Collection(rc), units_(std::move(units)) {
    groupName = "EllipseCollection";
    withoutOffsets();
    paths = {shapes::circle(0, 0, 1, rc)};
}

void EllipseCollection::beforeDraw() {
    transforms.clear();
    if (!fits()) return;
    // _set_transforms: each ellipse's axes in pixels (with 'xy', in data units, which the transform then scales)
    double scale = 1;
    if (units_ == "x" || units_ == "width") scale = axes->bbox->width() / (units_ == "x" ? axes->viewLim->width() : 1);
    if (units_ == "y" || units_ == "height") scale = axes->bbox->height() / (units_ == "y" ? axes->viewLim->height() : 1);
    if (units_ == "inches") scale = figure->root().dpi;
    if (units_ == "points") scale = figure->root().dpi / 72.0;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        const double w = 0.5 * widths[i] * scale, h = 0.5 * heights[heights.size() == 1 ? 0 : i] * scale;
        const double angle = angles[angles.size() == 1 ? 0 : i] * (M_PI / 180.0), sine = std::sin(angle), cosine = std::cos(angle);
        transforms.push_back(transforms::Matrix{w * cosine, h * -sine, 0.0, w * sine, h * cosine, 0.0});
    }
    if (units_ == "xy") {
        transforms::Matrix m = axes->transData->matrix();
        m.tx = m.ty = 0;
        transform = std::make_shared<transforms::Affine2D>(m);
    }
}

PatchCollection::PatchCollection(const rc::Params& rc, const std::vector<const Patch*>& patches, bool matchOriginal) : Collection(rc) {
    groupName = "PatchCollection";
    withoutOffsets();
    setPatches(patches);
    if (!matchOriginal) return;
    ColorArg faces, edges;
    faces.kind = edges.kind = ColorArg::Colors;
    std::vector<double> widths;
    std::vector<Dashes> dashes;
    std::vector<bool> smooth;
    for (const Patch* p : patches) {
        const colors::Rgba face = p->fill() ? p->facecolorRgba() : colors::Rgba{0, 0, 0, 0}, edge = p->edgecolorRgba();
        faces.colors.emplace_back(std::vector<double>(face.begin(), face.end()));
        edges.colors.emplace_back(std::vector<double>(edge.begin(), edge.end()));
        widths.push_back(p->linewidth());
        dashes.push_back(p->unscaledDashes());
        smooth.push_back(p->antialiased);
    }
    setFacecolor(faces);
    setEdgecolor(edges);
    setLinewidths(widths);
    setDashPatterns(dashes);
    setAntialiaseds(smooth);
}

void PatchCollection::setPatches(const std::vector<const Patch*>& patches) {
    paths.clear();
    for (const Patch* patch : patches) {
        // patch.get_transform().transform_path(patch.get_path())
        const auto t = patch->fullTransform();
        if (t->isIdentity()) {  // (the path as it is: a matrix would make a zero of a negative zero)
            paths.push_back(patch->path());
            continue;
        }
        Path p = transformPathNonAffine(patch->path(), *t);
        std::vector<double> v = *p.vertices;
        const transforms::Matrix m = t->matrix();
        for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
            const auto q = transforms::apply(m, v[i], v[i + 1]);
            v[i] = q[0], v[i + 1] = q[1];
        }
        p.vertices = std::make_shared<const std::vector<double>>(std::move(v));
        paths.push_back(std::move(p));
    }
}

}  // namespace calculate_plot::engine

namespace calculate_plot::engine {

void Renderer::drawQuadMesh(const GC& gc, const transforms::Matrix& master, int meshWidth, int meshHeight,
                            const std::vector<std::array<double, 2>>& coordinates,
                            const std::vector<std::array<double, 2>>& offsets, const transforms::Matrix& offsetTrans,
                            const std::vector<std::array<double, 4>>& facecolors, bool antialiased,
                            const std::vector<std::array<double, 4>>& edgecolors) {
    // RendererBase.draw_quad_mesh: QuadMesh._convert_mesh_to_paths, then draw_path_collection with the gc's width
    PathCollectionArgs a;
    a.master = master;
    const int cols = meshWidth + 1;
    for (int r = 0; r < meshHeight; ++r)
        for (int c = 0; c < meshWidth; ++c) {
            const auto& p00 = coordinates[std::size_t(r) * cols + c];
            const auto& p01 = coordinates[std::size_t(r) * cols + c + 1];
            const auto& p11 = coordinates[std::size_t(r + 1) * cols + c + 1];
            const auto& p10 = coordinates[std::size_t(r + 1) * cols + c];
            a.paths.push_back(Path::make({p00[0], p00[1], p01[0], p01[1], p11[0], p11[1], p10[0], p10[1], p00[0], p00[1]}, {}, rc()));
        }
    a.offsets = offsets;
    a.offsetTrans = offsetTrans;
    a.facecolors = facecolors;
    a.edgecolors = edgecolors;
    a.linewidths = {gc.linewidth};
    a.dashes = {};
    a.antialiaseds = {antialiased};
    a.urls = {std::nullopt};
    drawPathCollection(gc, a);
}

QuadMesh::QuadMesh(const rc::Params& rc, int rows, int cols, std::vector<std::array<double, 2>> coordinates, bool gouraud,
                   bool antialiased)
    : Collection(rc), rows_(rows), cols_(cols), coordinates_(std::move(coordinates)), gouraud_(gouraud), antialiased_(antialiased) {
    groupName = "QuadMesh";
    withoutOffsets();
}

std::vector<Path> QuadMesh::cellPaths() const {
    std::vector<Path> out;
    for (int r = 0; r + 1 < rows_; ++r)
        for (int c = 0; c + 1 < cols_; ++c) {
            const auto &a = coordinates_[std::size_t(r * cols_ + c)], &b = coordinates_[std::size_t(r * cols_ + c + 1)];
            const auto &d = coordinates_[std::size_t((r + 1) * cols_ + c)], &e = coordinates_[std::size_t((r + 1) * cols_ + c + 1)];
            out.push_back(Path::make({a[0], a[1], b[0], b[1], e[0], e[1], d[0], d[1], a[0], a[1]}, {}, rc_));
        }
    return out;
}

Collection::DataLim QuadMesh::dataLim(const transforms::TransformPtr& transData) const {
    // (get_transform() - transData).transform_bbox(_bbox), the box of the corners; it has no minpos
    DataLim d;
    const double inf = std::numeric_limits<double>::infinity();
    d.points = {inf, inf, -inf, -inf};
    d.minpos = {inf, inf};
    for (const auto& p : coordinates_) {
        d.points[0] = std::min(d.points[0], p[0]), d.points[2] = std::max(d.points[2], p[0]);
        d.points[1] = std::min(d.points[1], p[1]), d.points[3] = std::max(d.points[3], p[1]);
    }
    const auto t = transforms::subtract(transform, transData);
    if (t->isIdentity()) return d;
    const auto lo = t->transform(d.points[0], d.points[1]), hi = t->transform(d.points[2], d.points[3]);
    d.points = {lo[0], lo[1], hi[0], hi[1]};
    return d;
}

void QuadMesh::draw(Renderer& renderer) {
    if (!visible) return;
    renderer.openGroup(groupName, gid);
    std::string problem;
    if (!updateScalarMappable(&problem)) {
        renderer.unsupported(problem);
        renderer.closeGroup(groupName);
        return;
    }
    // a transform that is not affine is applied to the coordinates; the identity is drawn with
    std::vector<std::array<double, 2>> coords = coordinates_;
    transforms::Matrix master = transform->matrix();
    if (!transform->isAffine()) {
        const auto masks = [&](const Axis& axis) { return maskedCoordinates && (axis.logScale() || axis.scale() == "logit"); };
        const bool masked[2] = {axes && masks(*axes->xaxis), axes && masks(*axes->yaxis)};
        for (auto& p : coords) {
            auto q = transform->transformNonAffine(p[0], p[1]);
            for (std::size_t d = 0; d < 2; ++d)
                if (masked[d] && std::isfinite(p[d]) && !std::isfinite(q[d])) q[d] = 1.0;
            p = transforms::apply(master, q[0], q[1]);
        }
        master = transforms::Matrix{};
    }
    GC gc = renderer.newGc();
    gc.snap = drawnSnap(renderer);
    setGcClip(gc);
    gc.linewidth = linewidths().empty() ? 0.0 : linewidths()[0];
    const auto& faces = facecolorsResolved();
    if (gouraud_) {
        // _convert_mesh_to_triangles: four triangles a cell, to its centre; a masked value makes the triangles
        // that reach its corner go
        std::vector<colors::Rgba> c = faces;
        if (array)
            for (std::size_t i = 0; i < c.size() && i < array->data.size(); ++i)
                if (array->masked(i)) c[i][3] = std::numeric_limits<double>::quiet_NaN();
        std::vector<std::array<std::array<double, 2>, 3>> triangles;
        std::vector<std::array<std::array<double, 4>, 3>> colors;
        for (int r = 0; r + 1 < rows_; ++r)
            for (int k = 0; k + 1 < cols_; ++k) {
                const std::size_t ia = std::size_t(r) * cols_ + k, ib = ia + 1, ic = ia + cols_ + 1, id = ia + cols_;
                const auto centre2 = [&](std::size_t q) {
                    return (((coords[ia][q] + coords[ib][q]) + coords[ic][q]) + coords[id][q]) / 4.0;
                };
                const auto centre4 = [&](std::size_t q) { return (((c[ia][q] + c[ib][q]) + c[ic][q]) + c[id][q]) / 4.0; };
                const std::array<double, 2> pc{centre2(0), centre2(1)};
                const std::array<double, 4> cc{centre4(0), centre4(1), centre4(2), centre4(3)};
                const std::size_t corners[5] = {ia, ib, ic, id, ia};
                for (int t = 0; t < 4; ++t) {
                    if (std::isnan(cc[3])) continue;
                    const std::size_t u = corners[t], v = corners[t + 1];
                    triangles.push_back({coords[u], coords[v], pc});
                    colors.push_back({c[u], c[v], cc});
                }
            }
        renderer.drawGouraudTriangles(gc, triangles, colors, master);
    } else {
        renderer.drawQuadMesh(gc, master, cols_ - 1, rows_ - 1, coords, offsets, offsetTransform->matrix(), faces,
                              antialiased_, edgecolors());
    }
    renderer.closeGroup(groupName);
}

TriMesh::TriMesh(const rc::Params& rc, std::vector<std::array<std::array<double, 2>, 3>> corners, std::vector<std::array<int, 3>> points)
    : Collection(rc), corners_(std::move(corners)), points_(std::move(points)) {
    groupName = "TriMesh";
    withoutOffsets();
    // convert_mesh_to_paths: a path of the three corners each
    for (const auto& c : corners_) paths.push_back(Path::make({c[0][0], c[0][1], c[1][0], c[1][1], c[2][0], c[2][1]}, {}, rc));
}

void TriMesh::draw(Renderer& renderer) {
    if (!visible) return;
    renderer.openGroup(groupName, gid);
    std::string problem;
    if (!updateScalarMappable(&problem)) {
        renderer.unsupported(problem);
        renderer.closeGroup(groupName);
        return;
    }
    // (draw_gouraud_triangles takes transform.frozen(): its affine part)
    if (!transform->isAffine()) {
        renderer.unsupported("Gouraud-shaded triangles on a scale or projection that is not linear are not supported yet");
        renderer.closeGroup(groupName);
        return;
    }
    GC gc = renderer.newGc();
    setGcClip(gc);
    gc.linewidth = linewidths().empty() ? 0.0 : linewidths()[0];
    const auto& faces = facecolorsResolved();  // of each point: self._facecolors[triangles]
    std::vector<std::array<std::array<double, 4>, 3>> colors;
    for (const auto& t : points_) {
        std::array<std::array<double, 4>, 3> c{};
        for (std::size_t k = 0; k < 3; ++k) {
            const auto& f = faces[faces.size() == 1 ? 0 : std::size_t(t[k])];
            c[k] = {f[0], f[1], f[2], f[3]};
        }
        colors.push_back(c);
    }
    renderer.drawGouraudTriangles(gc, corners_, colors, transform->matrix());
    renderer.closeGroup(groupName);
}

std::vector<bool> PolyQuadMesh::unmaskedCells(int rows, int cols, const std::vector<std::array<double, 2>>& c,
                                              const std::vector<bool>& cellMasked) {
    // _get_unmasked_polys: a cell with a masked corner (X or Y) or a masked value is not drawn
    const auto bad = [&](int r, int k) {
        const auto& p = c[std::size_t(r) * cols + k];
        return !std::isfinite(p[0]) || !std::isfinite(p[1]);
    };
    std::vector<bool> out;
    for (int r = 0; r + 1 < rows; ++r)
        for (int k = 0; k + 1 < cols; ++k) {
            const std::size_t cell = std::size_t(r) * (cols - 1) + k;
            const bool masked = bad(r, k) || bad(r + 1, k + 1) || bad(r, k + 1) || bad(r + 1, k) ||
                                (cell < cellMasked.size() && cellMasked[cell]);
            out.push_back(!masked);
        }
    return out;
}

std::vector<std::vector<std::array<double, 2>>> PolyQuadMesh::cells(int rows, int cols, const std::vector<std::array<double, 2>>& c,
                                                                    const std::vector<bool>& unmasked) {
    // _set_unmasked_verts: (X1, Y1) .. (X4, Y4) of each cell drawn, then the first again
    std::vector<std::vector<std::array<double, 2>>> verts;
    for (int r = 0; r + 1 < rows; ++r)
        for (int k = 0; k + 1 < cols; ++k) {
            if (!unmasked[std::size_t(r) * (cols - 1) + k]) continue;
            const auto at = [&](int rr, int kk) { return c[std::size_t(rr) * cols + kk]; };
            verts.push_back({at(r, k), at(r + 1, k), at(r + 1, k + 1), at(r, k + 1), at(r, k)});
        }
    return verts;
}

PolyQuadMesh::PolyQuadMesh(const rc::Params& rc, int rows, int cols, const std::vector<std::array<double, 2>>& coordinates,
                           const std::vector<bool>& cellMasked)
    : PolyCollection(rc, cells(rows, cols, coordinates, unmaskedCells(rows, cols, coordinates, cellMasked))),
      unmasked_(unmaskedCells(rows, cols, coordinates, cellMasked)) {
    groupName = "PolyQuadMesh";
}

std::vector<colors::Rgba> PolyQuadMesh::facecolors() const {
    const auto fc = Collection::facecolors();
    if (fc.size() != unmasked_.size()) return fc;  // (the mapping is off)
    std::vector<colors::Rgba> out;
    for (std::size_t i = 0; i < fc.size(); ++i)
        if (unmasked_[i]) out.push_back(fc[i]);
    return out;
}

std::vector<colors::Rgba> PolyQuadMesh::edgecolors() const {
    const auto ec = Collection::edgecolors();
    if (ec.size() != unmasked_.size()) return ec;
    std::vector<colors::Rgba> out;
    for (std::size_t i = 0; i < ec.size(); ++i)
        if (unmasked_[i]) out.push_back(ec[i]);
    return out;
}

}  // namespace calculate_plot::engine
