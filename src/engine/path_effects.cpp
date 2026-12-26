// Derived from Matplotlib 3.11.2: lib/matplotlib/patheffects.py, lib/matplotlib/backend_bases.py (RendererBase's
// draw_markers, draw_path_collection and _draw_text_as_path), lib/matplotlib/path.py (Path.to_polygons).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/path_effects.hpp"

#include "agg/path_text.h"
#include "engine/text_path.hpp"
#include "support/histogram.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::engine {

namespace {

using Face = std::optional<std::vector<double>>;

transforms::Matrix translated(transforms::Matrix m, double x, double y) {
    m.tx += x, m.ty += y;
    return m;
}

// Path.to_polygons(closed_only=False): the subpaths as lines of points, curves made straight
std::vector<::Polygon> toPolygons(const Path& path) {
    std::vector<::Polygon> out;
    if (path.size() == 0) return out;
    if (!path.codes) {
        out.emplace_back();
        for (std::size_t i = 0; i < path.size(); ++i) out[0].emplace_back((*path.vertices)[2 * i], (*path.vertices)[2 * i + 1]);
        return out;
    }
    mpl::PathIterator it(path.vertices, path.codes, path.shouldSimplify, path.simplifyThreshold);
    agg::trans_affine identity;
    convert_path_to_polygons(it, identity, 0.0, 0.0, false, out);
    return out;
}

}  // namespace

void PathEffect::drawPath(Renderer& renderer, const EffectPath& p) const {
    effect(renderer, p);
    if (withNormal) renderer.drawPath(p.gc, p.path, p.affine, p.face);
}

void PathEffect::effect(Renderer& renderer, const EffectPath& p) const { renderer.drawPath(p.gc, p.path, p.affine, p.face); }

transforms::Matrix PathEffect::shifted(Renderer& renderer, const transforms::Matrix& affine) const {
    return transforms::dot(translated({}, renderer.pointsToPixels(offset[0]), renderer.pointsToPixels(offset[1])), affine);
}

void PathEffect::updateGc(GC& gc) const {
    for (const auto& update : updates) update(gc);
}

void Stroke::effect(Renderer& renderer, const EffectPath& p) const {
    GC gc = p.gc;
    updateGc(gc);
    renderer.drawPath(gc, p.path, shifted(renderer, p.affine), p.face);
}

void SimplePatchShadow::effect(Renderer& renderer, const EffectPath& p) const {
    GC gc = p.gc;
    std::vector<double> shadow;
    if (face) {
        shadow.assign(face->begin(), face->end());
        gc.faceAlphaInt = faceAlphaInt, gc.faceNumpy = false;
    } else {
        if (p.face && p.faceArray)
            return support::noteRaised("The truth value of an array with more than one element is ambiguous. Use a.any() or a.all()");
        for (std::size_t k = 0; k < 3; ++k) shadow.push_back((p.face ? (*p.face)[k] : 1.0) * rho);
        gc.faceAlphaInt = false;
        if (!p.face) gc.faceNumpy = false;
    }
    gc.setForeground({0, 0, 0, 0});
    gc.setAlpha(alpha);
    gc.linewidth = 0;
    updateGc(gc);
    renderer.drawPath(gc, p.path, shifted(renderer, p.affine), shadow);
}

void SimpleLineShadow::effect(Renderer& renderer, const EffectPath& p) const {
    GC gc = p.gc;
    if (color) gc.setForeground({color->begin(), color->end()});
    else gc.setForeground({gc.rgb[0] * rho, gc.rgb[1] * rho, gc.rgb[2] * rho, 1.0});
    gc.setAlpha(alpha);
    updateGc(gc);
    renderer.drawPath(gc, p.path, shifted(renderer, p.affine), std::nullopt);
}

void PathPatchEffect::effect(Renderer& renderer, const EffectPath& p) const {
    patch_->setPath(p.path);
    patch_->transform = std::make_shared<transforms::Affine2D>(shifted(renderer, p.affine));
    patch_->clipBox = std::static_pointer_cast<const transforms::BboxBase>(p.gc.cliprectIdentity);
    if (p.gc.clippath && !patch_->clipPath) {
        patch_->clipPath = p.gc.clippath;
        patch_->clipPath->identity = std::make_shared<const int>(0);  // (a new TransformedPath)
    }
    patch_->draw(renderer);
}

void TickedStroke::effect(Renderer& renderer, const EffectPath& p) const {
    GC gc = p.gc;
    updateGc(gc);
    const transforms::Matrix trans = shifted(renderer, p.affine);
    const double theta = -(angle * (3.14159265358979323846 / 180.0));  // np.radians
    const double c = std::cos(theta), s = std::sin(theta);
    const double spacingPx = renderer.pointsToPixels(spacing);
    // the ticks are placed in pixels, along the path made of straight lines
    std::vector<double> moved = *p.path.vertices;
    for (std::size_t i = 0; i + 1 < moved.size(); i += 2) {
        const auto q = transforms::apply(p.affine, moved[i], moved[i + 1]);
        moved[i] = q[0], moved[i + 1] = q[1];
    }
    const Path pixels = Path::make(std::move(moved), p.path.codes ? *p.path.codes : std::vector<unsigned char>{}, renderer.rc());
    const transforms::Matrix back = transforms::dot(trans, transforms::inverse(p.affine));
    for (const ::Polygon& line : toPolygons(pixels)) {
        if (line.size() < 2) continue;
        std::vector<double> x, y, at{0.0};
        for (const ::XY& v : line) x.push_back(v.x), y.push_back(v.y);
        double sum = 0;
        for (std::size_t i = 1; i < x.size(); ++i) {
            const double d = std::hypot(x[i] - x[i - 1], y[i] - y[i - 1]);
            sum = i == 1 ? d : sum + d;
            at.push_back(sum);
        }
        const double total = at.back();
        const double count = std::ceil(total / spacingPx) - 1;
        if (std::isnan(count)) return support::noteRaised("cannot convert float NaN to integer");
        if (std::isinf(count)) return support::noteRaised("cannot convert float infinity to integer");
        if (count < 0) return support::noteRaised("Number of samples, " + std::to_string((long long)count) + ", must be non-negative.");
        if (count > 1e6) return renderer.unsupported("TickedStroke with more than a million ticks is not supported");
        const std::vector<double> ticks = count == 0 ? std::vector<double>{} : support::npLinspace(spacingPx / 2, total - spacingPx / 2, (long long)count);
        const double delta = spacing * .001;
        std::vector<double> ahead = ticks;
        for (double& v : ahead) v += delta;
        const auto xTick = support::npInterp(ticks, at, x), yTick = support::npInterp(ticks, at, y);
        const auto xAhead = support::npInterp(ahead, at, x), yAhead = support::npInterp(ahead, at, y);
        std::vector<double> xyt;
        std::vector<unsigned char> codes;
        for (std::size_t i = 0; i < ticks.size(); ++i) {
            double u = (xAhead[i] - xTick[i]) / delta, v = (yAhead[i] - yTick[i]) / delta;
            const double n = std::hypot(u, v);
            if (n == 0) u = v = 0;
            else u /= n, v /= n;
            // np.dot(uv, trans_matrix): of several rows OpenBLAS fuses the second product, of one row neither
            const auto dot = [&](double a, double b) { return ticks.size() == 1 ? u * a + v * b : std::fma(v, b, u * a); };
            const double dx = dot(c, s) * length * spacingPx, dy = dot(-s, c) * length * spacingPx;
            for (double w : {xTick[i], yTick[i], xTick[i] + dx, yTick[i] + dy}) xyt.push_back(w);
            codes.push_back(MOVETO), codes.push_back(LINETO);
        }
        Path marks = Path::make(std::move(xyt), codes, renderer.rc());
        if (codes.empty()) marks.codes = std::make_shared<const std::vector<unsigned char>>();
        renderer.drawPath(gc, marks, back, p.face);
    }
}

void PathEffectRenderer::drawPath(const GC& gc, const Path& path, const transforms::Matrix& affine, const Face& face) {
    for (const auto& e : effects_) e->drawPath(renderer_, {gc, path, affine, face});
}

void PathEffectRenderer::drawMarkers(const GC& gc, const Path& markerPath, const transforms::Matrix& markerTrans, const Path& path,
                                     const transforms::Matrix& trans, const Face& face) {
    if (path.codes) return renderer_.unsupported("path effects of markers on a path with codes are not supported yet");
    // each effect draws every marker before the next effect starts
    for (const auto& e : effects_)
        for (std::size_t i = 0; i < path.size(); ++i) {
            const auto at = transforms::apply(trans, (*path.vertices)[2 * i], (*path.vertices)[2 * i + 1]);
            if (!std::isfinite(at[0]) || !std::isfinite(at[1])) continue;
            e->drawPath(renderer_, {gc, markerPath, transforms::dot(translated({}, at[0], at[1]), markerTrans), face});
        }
}

void PathEffectRenderer::drawPathCollection(const GC& gc, const PathCollectionArgs& a) {
    // _iter_collection_raw_paths and _iter_collection
    if ((a.facecolors.empty() && a.edgecolors.empty() && a.hatchcolors.empty()) || a.paths.empty()) return;
    const std::size_t ids = std::max(a.paths.size(), a.transforms.size()), n = std::max(ids, a.offsets.size());
    for (const auto& e : effects_) {
        GC gc0 = gc;
        gc0.faceNumpy = true, gc0.faceAlphaInt = false;
        if (a.edgecolors.empty()) gc0.linewidth = 0;
        for (std::size_t i = 0; i < n; ++i) {
            const std::size_t id = i % ids;
            std::array<double, 2> o{0, 0};
            if (!a.offsets.empty()) {
                const auto& given = a.offsets[i % a.offsets.size()];
                o = transforms::apply(a.offsetTrans, given[0], given[1]);
            }
            if (!std::isfinite(o[0]) || !std::isfinite(o[1])) continue;
            if (!a.edgecolors.empty()) {
                if (!a.linewidths.empty()) gc0.linewidth = a.linewidths[i % a.linewidths.size()];
                if (!a.dashes.empty()) {
                    const auto& d = a.dashes[i % a.dashes.size()];
                    if (const char* problem = gc0.setDashes(d.first, d.second)) return support::noteRaised(problem);
                }
                const auto& edge = a.edgecolors[i % a.edgecolors.size()];
                if (edge[3] == 0) gc0.linewidth = 0;
                else gc0.setForeground({edge.begin(), edge.end()});
            }
            if (!a.hatchcolors.empty()) {
                const auto& h = a.hatchcolors[i % a.hatchcolors.size()];
                gc0.hatchColor = std::vector<double>(h.begin(), h.end());
            }
            Face face;
            if (!a.facecolors.empty()) {
                const auto& f = a.facecolors[i % a.facecolors.size()];
                if (f[3] != 0) face = std::vector<double>(f.begin(), f.end());
            }
            if (!a.antialiaseds.empty()) gc0.antialiased = a.antialiaseds[i % a.antialiaseds.size()];
            if (!a.urls.empty()) gc0.url = a.urls[i % a.urls.size()];
            transforms::Matrix m = a.transforms.empty() ? a.master : transforms::dot(a.master, a.transforms[id % a.transforms.size()]);
            if (o[0] != 0 || o[1] != 0) m = translated(m, o[0], o[1]);
            e->drawPath(renderer_, {gc0, a.paths[id % a.paths.size()], m, face, true});
        }
    }
}

void PathEffectRenderer::drawText(const GC& gc, double x, double y, const std::string& s, const FontSpec& font, double angle,
                                  bool ismath, const TextOptions& mtext) {
    Path path;
    std::string error;
    if (!textPath(fontCache(), s, font, ismath, mtext, locale(), rc(), &path, &error)) return unsupported(error);
    transforms::Affine2D t;
    t.scale(pointsToPixels(font.size) / kTextPathScale);
    t.rotateDeg(angle);
    t.translate(x, flipy() ? height() - y : y);
    GC gc0 = gc;
    gc0.linewidth = 0;
    drawPath(gc0, path, t.matrix(), gc.rgb);
}

}  // namespace calculate_plot::engine
