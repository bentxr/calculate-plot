// Derived from Matplotlib 3.11.2: lib/matplotlib/lines.py (segment_hits, Line2D.contains), collections.py
// (Collection.contains), image.py (_ImageBase.contains) and src/_path.h (point_in_path_collection).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/picking.hpp"

#include "engine/artist3d.hpp"

#include "agg/path_queries.h"
#include "engine/axes.hpp"
#include "engine/collections.hpp"
#include "engine/engine.hpp"
#include "engine/figure.hpp"
#include "engine/image.hpp"
#include "engine/lines.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::engine {
namespace {

constexpr double kPickRadius = 5.0;  // of lines (points) and collections (pixels)

double squared(double v) { return v * v; }

// The line's vertices in pixels, those of its draw style
std::vector<std::array<double, 2>> pixelsOf(Line2D& line) {
    std::string problem;
    const auto t = line.displayTransform(&problem);
    const Path p = transformPathNonAffine(line.drawnPath(), *t);
    const transforms::Matrix m = t->matrix();
    std::vector<std::array<double, 2>> out(p.size());
    for (std::size_t i = 0; i < out.size(); ++i) {
        const double x = (*p.vertices)[2 * i], y = (*p.vertices)[2 * i + 1];
        out[i] = {m.sx * x + m.shx * y + m.tx, m.shy * x + m.sy * y + m.ty};
    }
    return out;
}

// The points of the line's data in pixels
std::vector<std::array<double, 2>> dataPixels(Line2D& line) {
    std::string problem;
    const auto t = line.displayTransform(&problem);
    const std::vector<double>&xs = line.xdata(), &ys = line.ydata();
    std::vector<std::array<double, 2>> out(xs.empty() || ys.empty() ? 0 : std::max(xs.size(), ys.size()));
    for (std::size_t i = 0; i < out.size(); ++i) out[i] = t->transform(xs[xs.size() == 1 ? 0 : i], ys[ys.size() == 1 ? 0 : i]);
    return out;
}

std::vector<int> lineHits(const Line2D& line, const std::vector<std::array<double, 2>>& at, double x, double y, double radius) {
    const double r2 = squared(radius);
    std::vector<int> points, segments;
    std::vector<bool> near(at.size());
    for (std::size_t i = 0; i < at.size(); ++i)
        if ((near[i] = squared(x - at[i][0]) + squared(y - at[i][1]) <= r2)) points.push_back(int(i));
    if (line.linestyle() == "None") return points;
    for (std::size_t i = 0; i + 1 < at.size(); ++i) {  // segment_hits
        if (near[i] || near[i + 1]) continue;
        const double dx = at[i + 1][0] - at[i][0], dy = at[i + 1][1] - at[i][1];
        const double u = ((x - at[i][0]) * dx + (y - at[i][1]) * dy) / (squared(dx) + squared(dy));
        if (u >= 0 && u <= 1 && squared(x - (at[i][0] + u * dx)) + squared(y - (at[i][1] + u * dy)) <= r2) segments.push_back(int(i));
    }
    points.insert(points.end(), segments.begin(), segments.end());
    if (line.drawstyle().rfind("steps", 0) == 0)
        for (int& i : points) i /= 2;
    return points;
}

// Calls fn(item, path, transform, offset) for every item of a collection; `offset` is where it is put, in pixels, if it is
template <typename Fn> void eachItem(const Collection& c, const Fn& fn) {
    const auto* mesh = dynamic_cast<const QuadMesh*>(&c);
    std::vector<Path> paths = mesh ? mesh->cellPaths() : c.paths;
    if (paths.empty()) return;
    if (!c.transform->isAffine())
        for (Path& p : paths) p = transformPathNonAffine(p, *c.transform);
    const auto affine = [](const transforms::Matrix& m) { return agg::trans_affine(m.sx, m.shy, m.shx, m.sy, m.tx, m.ty); };
    const agg::trans_affine master = affine(c.transform->matrix());
    const std::size_t count = std::max(paths.size(), c.offsets.size()), transforms = std::min(c.transforms.size(), count);
    const bool masked = c.maskedOffsets || (c.axes && (c.axes->xaxis->hasUnits() || c.axes->yaxis->hasUnits()));
    const agg::trans_affine offsetMatrix = affine(c.offsetTransform ? c.offsetTransform->matrix() : transforms::Matrix{});
    const bool offsetIsAffine = !c.offsetTransform || c.offsetTransform->isAffine();
    for (std::size_t i = 0; i < count; ++i) {
        agg::trans_affine trans = master;
        if (transforms) trans = affine(c.transforms[i % transforms]), trans *= master;
        std::optional<std::array<double, 2>> offset;
        if (!c.offsets.empty()) {
            std::array<double, 2> o = c.offsets[i % c.offsets.size()];
            if (!offsetIsAffine) o = masked ? c.offsetTransform->transformNonAffineMasked(o[0], o[1]) : c.offsetTransform->transformNonAffine(o[0], o[1]);
            offsetMatrix.transform(&o[0], &o[1]);
            trans *= agg::trans_affine_translation(o[0], o[1]);
            if (!c.noOffsets) offset = o;
        }
        fn(i, paths[i % paths.size()], trans, offset);
    }
}

// The box of a path's control points in pixels: x0, y0, x1, y1 (inverted when it has none)
std::array<double, 4> boxOf(const Path& path, const agg::trans_affine& trans) {
    const double inf = std::numeric_limits<double>::infinity();
    std::array<double, 4> box{inf, inf, -inf, -inf};
    for (std::size_t k = 0; k < path.size(); ++k) {
        double x = (*path.vertices)[2 * k], y = (*path.vertices)[2 * k + 1];
        trans.transform(&x, &y);
        if (std::isfinite(x) && std::isfinite(y)) box = {std::min(box[0], x), std::min(box[1], y), std::max(box[2], x), std::max(box[3], y)};
    }
    return box;
}

// Where an item is: its offset, or the middle of its box
std::array<double, 2> middleOf(const std::array<double, 4>& box, const std::optional<std::array<double, 2>>& offset) {
    if (offset) return *offset;
    if (!(box[0] <= box[2])) return {std::nan(""), std::nan("")};
    return {(box[0] + box[2]) / 2, (box[1] + box[3]) / 2};
}

// The items of a collection on whose outline, a stroke of the pick radius to each side, the point is; with `inside`, also those
// that have it inside. And how far the point is from the item.
struct ItemHit {
    int item;
    double distance;
};
std::vector<ItemHit> itemHits(const Collection& c, double x, double y, bool inside) {
    const bool isMesh = dynamic_cast<const QuadMesh*>(&c) != nullptr;
    std::vector<ItemHit> out;
    eachItem(c, [&](std::size_t i, const Path& path, agg::trans_affine& trans, const std::optional<std::array<double, 2>>& offset) {
        // far from the box of its control points, corners of the stroke included, it cannot be
        const std::array<double, 4> box = boxOf(path, trans);
        constexpr double reach = 5 * kPickRadius;
        if (!(x >= box[0] - reach && x <= box[2] + reach && y >= box[1] - reach && y <= box[3] + reach)) return;
        mpl::PathIterator on(path.vertices, path.codes, path.shouldSimplify, path.simplifyThreshold);
        bool hit = !isMesh && mpl::point_on_path(x, y, kPickRadius, on, trans);
        if (!hit && (inside || isMesh)) {  // (a QuadMesh has a pick radius of 0: inside a cell)
            mpl::PathIterator in(path.vertices, path.codes, path.shouldSimplify, path.simplifyThreshold);
            hit = mpl::point_in_path(x, y, 0.0, in, trans);
        }
        const std::array<double, 2> middle = middleOf(box, offset);
        if (hit) out.push_back({int(i), squared(x - middle[0]) + squared(y - middle[1])});
    });
    return out;
}

// Where in the image's extent the point is, from 0 to 1 along x and up y; nothing outside
std::optional<std::array<double, 2>> inImage(const AxesImage& image, const Axes& axes, double x, double y) {
    if (!axes.patch->containsPoint(x, y)) return std::nullopt;
    const auto p = image.transform->inverted()->transform(x, y);
    const auto e = image.getExtent();
    if (!((p[0] - e[0]) * (p[0] - e[1]) <= 0) || !((p[1] - e[2]) * (p[1] - e[3]) <= 0)) return std::nullopt;
    return std::array<double, 2>{(p[0] - e[0]) / (e[1] - e[0]), (p[1] - e[2]) / (e[3] - e[2])};
}

// Which of the items that a collection was given the one drawn in that place is (markers and faces of 3D axes are drawn from the farthest)
std::size_t givenItem(const Collection& c, std::size_t drawn) {
    const auto* order = c.in3d ? c.in3d->drawnOrder() : nullptr;
    return order && drawn < order->size() ? (*order)[drawn] : drawn;
}

double lineRadius(const Axes& axes) { return axes.figure.root().dpi / 72.0 * kPickRadius; }

}  // namespace

std::optional<std::vector<int>> contains(Artist& artist, const Axes& axes, double x, double y) {
    std::vector<int> indices;
    if (auto* line = dynamic_cast<Line2D*>(&artist)) {
        indices = lineHits(*line, pixelsOf(*line), x, y, lineRadius(axes));
    } else if (const auto* collection = dynamic_cast<const Collection*>(&artist)) {
        if (collection->visible)
            for (const ItemHit& h : itemHits(*collection, x, y, false)) indices.push_back(h.item);
    } else if (const auto* patch = dynamic_cast<const Patch*>(&artist)) {
        return patch->containsPoint(x, y) ? std::optional<std::vector<int>>(indices) : std::nullopt;
    } else if (const auto* image = dynamic_cast<const AxesImage*>(&artist)) {
        return inImage(*image, axes, x, y) ? std::optional<std::vector<int>>(indices) : std::nullopt;
    }
    if (indices.empty()) return std::nullopt;
    return indices;
}

std::optional<Nearest> nearest(Artist& artist, const Axes& axes, double x, double y) {
    if (auto* line = dynamic_cast<Line2D*>(&artist)) {
        if (lineHits(*line, pixelsOf(*line), x, y, lineRadius(axes)).empty()) return std::nullopt;
        // the nearest of the line's points (not of the corners that steps have between them)
        const auto at = dataPixels(*line);
        std::optional<std::size_t> best;
        double least = std::numeric_limits<double>::infinity();
        for (std::size_t i = 0; i < at.size(); ++i)
            if (const double d = squared(x - at[i][0]) + squared(y - at[i][1]); d < least) least = d, best = i;
        return Nearest{best, at.size()};
    }
    if (const auto* collection = dynamic_cast<const Collection*>(&artist)) {
        const auto hits = itemHits(*collection, x, y, true);
        if (hits.empty()) return std::nullopt;
        // of equal distances the last, which is drawn over the others
        const ItemHit* best = &hits[0];
        for (const ItemHit& h : hits)
            if (h.distance <= best->distance) best = &h;
        const auto* mesh = dynamic_cast<const QuadMesh*>(collection);
        const std::size_t paths = mesh ? mesh->cells() : collection->paths.size();
        return Nearest{givenItem(*collection, std::size_t(best->item)), std::max(paths, collection->offsets.size())};
    }
    if (const auto* patch = dynamic_cast<const Patch*>(&artist)) return patch->containsPoint(x, y) ? std::optional<Nearest>(Nearest{0, 1}) : std::nullopt;
    if (const auto* image = dynamic_cast<const AxesImage*>(&artist)) {
        const auto at = inImage(*image, axes, x, y);
        if (!at) return std::nullopt;
        const std::size_t rows = std::size_t(image->data().rows), cols = std::size_t(image->data().cols);
        if (!rows || !cols) return std::nullopt;
        // the first row is at the extent's top with origin 'upper', at its bottom with 'lower'
        const double down = image->origin == "upper" ? 1 - (*at)[1] : (*at)[1];
        const std::size_t row = std::min(rows - 1, std::size_t(down * double(rows))), col = std::min(cols - 1, std::size_t((*at)[0] * double(cols)));
        return Nearest{row * cols + col, rows * cols};
    }
    return std::nullopt;
}

std::vector<bool> pointsInRegion(const std::vector<std::pair<double, double>>& corners, const std::vector<double>& x, const std::vector<double>& y) {
    std::vector<bool> out(std::min(x.size(), y.size()));
    if (corners.size() < 3) return out;
    const auto vertices = std::make_shared<std::vector<double>>();
    const double inf = std::numeric_limits<double>::infinity();
    std::array<double, 4> box{inf, inf, -inf, -inf};
    for (const auto& c : corners) {
        vertices->push_back(c.first), vertices->push_back(c.second);
        if (std::isfinite(c.first) && std::isfinite(c.second))
            box = {std::min(box[0], c.first), std::min(box[1], c.second), std::max(box[2], c.first), std::max(box[3], c.second)};
    }
    agg::trans_affine same;
    for (std::size_t i = 0; i < out.size(); ++i) {
        if (!(x[i] >= box[0] && x[i] <= box[2] && y[i] >= box[1] && y[i] <= box[3])) continue;  // (nor a NaN)
        mpl::PathIterator path(vertices, nullptr, false, 0.0);
        out[i] = mpl::point_in_path(x[i], y[i], 0.0, path, same);
    }
    return out;
}

std::vector<std::array<double, 2>> itemPoints(Artist& artist, bool across) {
    std::vector<std::array<double, 2>> out;
    if (auto* line = dynamic_cast<Line2D*>(&artist)) return dataPixels(*line);
    if (const auto* collection = dynamic_cast<const Collection*>(&artist)) {
        eachItem(*collection, [&](std::size_t, const Path& path, const agg::trans_affine& trans, const std::optional<std::array<double, 2>>& offset) {
            out.push_back(middleOf(offset ? std::array<double, 4>{} : boxOf(path, trans), offset));
        });
        const std::vector<std::array<double, 2>> drawn = out;
        for (std::size_t i = 0; i < drawn.size(); ++i)
            if (const std::size_t given = givenItem(*collection, i); given < out.size()) out[given] = drawn[i];
    } else if (const auto* bar = dynamic_cast<const Rectangle*>(&artist); bar && !bar->in3d) {
        out.push_back(bar->fullTransform()->transform(across ? 1.0 : 0.5, across ? 0.5 : 1.0));  // (of the unit square)
    } else if (const auto* patch = dynamic_cast<const Patch*>(&artist)) {
        const auto full = patch->fullTransform();
        const auto m = full->matrix();
        out.push_back(middleOf(boxOf(transformPathNonAffine(patch->shownPath(), *full), agg::trans_affine(m.sx, m.shy, m.shx, m.sy, m.tx, m.ty)), std::nullopt));
    } else if (const auto* image = dynamic_cast<const AxesImage*>(&artist)) {
        const auto e = image->getExtent();
        const int rows = image->data().rows, cols = image->data().cols;
        for (int r = 0; r < rows; ++r)
            for (int c = 0; c < cols; ++c) {
                const double up = (r + 0.5) / rows;  // from the extent's bottom, where the first row is with origin 'lower'
                out.push_back(image->transform->transform(e[0] + (c + 0.5) / cols * (e[1] - e[0]), e[2] + (image->origin == "upper" ? 1 - up : up) * (e[3] - e[2])));
            }
    }
    return out;
}

}  // namespace calculate_plot::engine
