// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/art3d.py (Text3D, Line3D, Path3DCollection, _zalpha, _get_data_scale,
// Line3DCollection, Poly3DCollection, Patch3D, PathPatch3D, Collection3D, _generate_normals, _shade_colors, _all_points_on_plane).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/artist3d.hpp"

#include "engine/axes3d.hpp"
#include "engine/collections.hpp"
#include "engine/lines.hpp"
#include "engine/text.hpp"
#include "support/histogram.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>

namespace calculate_plot::engine {

using proj3d::Vec3;

namespace {

constexpr double kNan = std::numeric_limits<double>::quiet_NaN();

double degrees(double radians) { return radians * (180.0 / 3.14159265358979323846); }  // math.degrees

}  // namespace

Vec3 juggled(double x, double y, double z, const std::string& direction) {
    if (direction == "x" || direction == "-y") return direction == "x" ? Vec3{z, x, y} : Vec3{y, z, x};
    if (direction == "y") return {x, z, y};
    if (direction == "-x") return {z, x, y};
    return {x, y, z};
}

double Text3D::project(Artist& artist, Axes3DState& axes) {
    Text& text = static_cast<Text&>(artist);
    Vec3 from = at;
    if (!axes.drawable(at) || (clipToLimits && !axes.inView(at))) from = {kNan, kNan, kNan};
    const std::vector<Vec3> ends = axes.onPane({from, {from[0] + direction[0], from[1] + direction[1], from[2] + direction[2]}});
    text.x = ends[0][0], text.y = ends[0][1];
    text.setExactRotation(Axes3DState::textAngle(degrees(std::atan2(ends[1][1] - ends[0][1], ends[1][0] - ends[0][0]))));
    return 0;
}

double Line3D::project(Artist& artist, Axes3DState& axes) {
    if (ofLists && !std::all_of(points.begin(), points.end(), [&](const Vec3& p) { return axes.drawable(p) && (!clipToLimits || axes.inView(p)); }))
        support::noteRaised("'list' object has no attribute 'shape'");
    const std::vector<Vec3> shown = axes.inFront(points, clipToLimits);
    std::vector<double> x, y;
    x.reserve(shown.size()), y.reserve(shown.size());
    for (const Vec3& p : shown) x.push_back(p[0]), y.push_back(p[1]);
    static_cast<Line2D&>(artist).setData(std::move(x), std::move(y));
    return 0;
}

const std::vector<double>& Markers3D::Ordered::ordered(const std::vector<double>& now, const std::vector<std::size_t>& order) {
    if (now != left) given = now;
    left = given;
    if (given.size() > 1 && given.size() == order.size())
        for (std::size_t i = 0; i < order.size(); ++i) left[i] = given[order[i]];
    return left;
}

double Markers3D::project(Artist& artist, Axes3DState& axes) {
    Collection& c = static_cast<Collection&>(artist);
    projected_ = true;
    const std::vector<Vec3> shown = axes.inFront(points, clipToLimits);
    // from the farthest, and those that are not seen before all; of two as far, the last one first
    order_.resize(shown.size());
    std::iota(order_.begin(), order_.end(), std::size_t(0));
    const auto depth = [&](std::size_t i) { return std::isnan(shown[i][2]) ? std::numeric_limits<double>::infinity() : shown[i][2]; };
    std::stable_sort(order_.begin(), order_.end(), [&](std::size_t a, std::size_t b) { return depth(a) < depth(b); });
    std::reverse(order_.begin(), order_.end());
    std::vector<std::array<double, 2>> offsets;
    offsets.reserve(shown.size());
    for (const std::size_t i : order_) offsets.push_back({shown[i][0], shown[i][1]});
    c.setOffsets(std::move(offsets));
    c.maskedOffsets = true;
    if (!shown.empty()) {
        c.setSizes(std::vector<double>(sizes_.ordered(c.sizes(), order_)));
        c.setExactLinewidths(widths_.ordered(c.linewidths(), order_));
    }
    const double inf = std::numeric_limits<double>::infinity();
    Vec3 low{inf, inf, inf}, high{-inf, -inf, -inf};
    depths_.clear();
    for (const Vec3& p : shown) {
        depths_.push_back(p[2]);
        if (std::isnan(p[2])) continue;
        for (std::size_t k = 0; k < 3; ++k) low[k] = std::min(low[k], p[k]), high[k] = std::max(high[k], p[k]);
    }
    const Vec3 d{high[0] - low[0], high[1] - low[1], high[2] - low[2]};
    scale_ = low[2] == inf ? 0 : std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return low[2] == inf ? kNan : low[2];
}

void Markers3D::shade(const Artist& artist, std::vector<colors::Rgba>* faces, std::vector<colors::Rgba>* edges) const {
    shadeOne(artist, faces), shadeOne(artist, edges);
}

void Markers3D::shadeOne(const Artist& artist, std::vector<colors::Rgba>* colors) const {
    std::vector<colors::Rgba>& all = *colors;
    std::optional<double> alpha = artist.alpha;
    std::vector<double> alphas;
    if (!projected_ && all.size() > 1) all.pop_back();  // (_z_markers_idx, slice(-1) at first: that of the legend stays so)
    if (!projected_) {
        if (alpha)
            for (colors::Rgba& one : all) one[3] = *alpha;
        return;
    }
    if (shaded && !(depths_.empty() || all.empty())) {
        // _zalpha: the farther, the more transparent
        double nearest = std::numeric_limits<double>::infinity();
        for (const double z : depths_)
            if (!std::isnan(z)) nearest = std::min(nearest, z);
        const double least = std::clamp(leastAlpha, 0.0, 1.0);
        std::vector<colors::Rgba> out;
        out.reserve(depths_.size());
        for (std::size_t i = 0; i < depths_.size(); ++i) {
            colors::Rgba one = all[all.size() == 1 ? 0 : i % all.size()];
            const double part = scale_ == 0 || std::isnan(depths_[i]) ? 1 : std::clamp(1 - (depths_[i] - nearest) / scale_, least, 1.0);
            one[3] = one[3] * part;
            out.push_back(one);
        }
        all = std::move(out);
        if (alpha)  // (the collection's alpha counts twice)
            for (const colors::Rgba& one : all) alphas.push_back(*alpha * one[3]);
    } else if (shaded) {
        all.clear();
    }
    if (all.size() > 1 && all.size() == order_.size()) {
        std::vector<colors::Rgba> sorted;
        std::vector<double> sortedAlphas;
        for (const std::size_t i : order_) {
            sorted.push_back(all[i]);
            if (!alphas.empty()) sortedAlphas.push_back(alphas[i]);
        }
        all = std::move(sorted), alphas = std::move(sortedAlphas);
    }
    for (std::size_t i = 0; i < all.size(); ++i)
        if (!alphas.empty()) all[i][3] = alphas[i];
        else if (alpha) all[i][3] = *alpha;
}

namespace {

// All the points of `groups` on the pane, one after another, and which of them are masked
std::vector<Vec3> together(const Points3D& groups, Axes3DState& axes, bool clip, std::vector<bool>* masked) {
    std::vector<Vec3> all;
    for (const auto& g : groups) all.insert(all.end(), g.begin(), g.end());
    masked->clear();
    for (const Vec3& p : all) masked->push_back(!axes.drawable(p) || (clip && !axes.inView(p)));
    return all.empty() ? all : axes.onPane(all);
}

std::vector<std::vector<std::array<double, 2>>> flat(const Points3D& groups, const std::vector<Vec3>& shown, const std::vector<bool>& masked) {
    std::vector<std::vector<std::array<double, 2>>> out;
    std::size_t k = 0;
    for (const auto& g : groups) {
        out.emplace_back();
        for (std::size_t i = 0; i < g.size(); ++i, ++k)
            out.back().push_back(masked[k] ? std::array<double, 2>{kNan, kNan} : std::array<double, 2>{shown[k][0], shown[k][1]});
    }
    return out;
}

// np.min of the depths that are not masked; NaN of none
double nearest(const std::vector<Vec3>& shown, const std::vector<bool>& masked) {
    double least = kNan;
    for (std::size_t i = 0; i < shown.size(); ++i) {
        if (masked[i]) continue;
        if (std::isnan(shown[i][2])) return kNan;
        least = std::isnan(least) ? shown[i][2] : std::min(least, shown[i][2]);
    }
    return least;
}

Vec3 cross(const Vec3& a, const Vec3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 minus(const Vec3& a, const Vec3& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
double length(const Vec3& a) { return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }

}  // namespace

double Segments3D::project(Artist& artist, Axes3DState& axes) {
    std::vector<bool> masked;
    const std::vector<Vec3> shown = together(lines, axes, clipToLimits, &masked);
    static_cast<LineCollection&>(artist).setSegments(shown.empty() ? std::vector<std::vector<std::array<double, 2>>>{} : flat(lines, shown, masked));
    const double least = nearest(shown, masked);
    return least > 1e9 ? 1e9 : least;
}

double Faces3D::project(Artist& artist, Axes3DState& axes) {
    std::vector<bool> masked;
    const std::vector<Vec3> shown = together(faces, axes, clipToLimits, &masked);
    std::size_t most = 0;
    for (const auto& f : faces) most = std::max(most, f.size());
    // the depth of each face, of its vertices that are not masked; one that has none is at 0 for the mean, very far else
    std::vector<double> depths;
    std::size_t k = 0;
    for (const auto& f : faces) {
        std::vector<double> z(most, 0.0);  // (the masked ones, and those that other faces have more, count as 0 in the sum)
        std::size_t count = 0;
        double least = 1e20, greatest = 1e20;
        for (std::size_t i = 0; i < f.size(); ++i, ++k) {
            if (masked[k]) continue;
            z[i] = shown[k][2];
            least = count == 0 || z[i] < least || std::isnan(z[i]) ? z[i] : least;
            greatest = count == 0 || z[i] > greatest || std::isnan(z[i]) ? z[i] : greatest;
            ++count;
        }
        depths.push_back(depth == Depth::Min ? least : depth == Depth::Max ? greatest : count == 0 ? 0.0 : support::npSum(z) / double(count));
    }
    order_.resize(faces.size());
    std::iota(order_.begin(), order_.end(), std::size_t(0));
    const auto key = [&](std::size_t i) { return std::isnan(depths[i]) ? std::numeric_limits<double>::infinity() : depths[i]; };
    std::stable_sort(order_.begin(), order_.end(), [&](std::size_t a, std::size_t b) { return key(a) < key(b); });
    std::reverse(order_.begin(), order_.end());
    std::vector<std::vector<std::array<double, 2>>> given = flat(faces, shown, masked), sorted;
    sorted.reserve(given.size());
    for (const std::size_t i : order_) {
        given[i].resize(most, {kNan, kNan});  // (all in one masked array)
        sorted.push_back(std::move(given[i]));
    }
    if (withCodes) {
        Collection& c = static_cast<Collection&>(artist);
        c.paths.clear();
        for (std::size_t i = 0; i < sorted.size(); ++i) {
            const std::size_t n = faces[order_[i]].size();
            std::vector<double> v;
            for (std::size_t j = 0; j < n; ++j) v.push_back(sorted[i][j][0]), v.push_back(sorted[i][j][1]);
            std::vector<unsigned char> codes(n, LINETO);
            if (n > 0) codes[0] = MOVETO, codes[n - 1] = CLOSEPOLY;
            c.paths.push_back(Path::make(std::move(v), std::move(codes), artist.rc()));
        }
    } else {
        static_cast<PolyCollection&>(artist).setVerts(sorted, closed);
    }
    if (sortPlace) return axes.projected({0, 0, *sortPlace})[2];
    return nearest(shown, masked);
}

void Faces3D::shade(const Artist&, std::vector<colors::Rgba>* faceColors, std::vector<colors::Rgba>* edgeColors) const {
    const std::size_t n = faces.size();
    // ndarray.repeat: each colour n times, so that of several that are not one for each only the first is left
    const auto each = [n](const std::vector<colors::Rgba>& c) {
        if (c.size() == n || c.empty()) return c;
        std::vector<colors::Rgba> out;
        for (const colors::Rgba& one : c) out.insert(out.end(), n, one);
        return out;
    };
    const std::vector<colors::Rgba> all = each(*faceColors), edges = each(*edgeColors);
    const auto sorted = [&](const std::vector<colors::Rgba>& c) {
        std::vector<colors::Rgba> out;
        for (const std::size_t i : order_) out.push_back(c[i]);
        return out;
    };
    if (edgeColors->size() == all.size() && !edges.empty()) *edgeColors = sorted(edges);
    *faceColors = all.empty() ? all : sorted(all);
}

double Outline3D::project(Artist& artist, Axes3DState& axes) {
    if (points.empty()) return support::noteRaised("not enough values to unpack (expected 3, got 0)"), kNan;
    // (matplotlib 3.11.2 breaks when it has to mask a vertex)
    for (const Vec3& p : points)
        if (!axes.drawable(p) || (clipToLimits && !axes.inView(p))) support::noteRaised("float() argument must be a string or a real number, not 'zip'");
    const std::vector<Vec3> shown = axes.inFront(points, clipToLimits);
    std::vector<double> v;
    for (const Vec3& p : shown) v.push_back(p[0]), v.push_back(p[1]);
    static_cast<Patch&>(artist).onPane = std::make_shared<const Path>(Path::make(std::move(v), codes ? *codes : std::vector<unsigned char>{}, artist.rc()));
    double least = shown[0][2];  // (min() of the values one by one: a first one that is masked stays)
    for (const Vec3& p : shown)
        if (p[2] < least) least = p[2];
    return least;
}

Paths3D::Paths3D(const Collection& c, const std::vector<double>& zs, const std::string& direction) {
    for (std::size_t i = 0; i < c.paths.size(); ++i) {
        places.emplace_back();
        const auto& v = *c.paths[i].vertices;
        for (std::size_t k = 0; k + 1 < v.size(); k += 2) places.back().push_back(juggled(v[k], v[k + 1], zs[zs.size() == 1 ? 0 : i], direction));
        codes.push_back(c.paths[i].codes);
    }
}

double Paths3D::project(Artist& artist, Axes3DState& axes) {
    Collection& c = static_cast<Collection&>(artist);
    double least = 1e9;
    bool some = false;
    c.paths.clear();
    for (std::size_t i = 0; i < places.size(); ++i) {
        std::vector<bool> masked;
        const std::vector<Vec3> shown = together({places[i]}, axes, clipToLimits, &masked);
        const std::string n = std::to_string(shown.size());
        if (shown.size() != 1 && shown.size() != 3 && std::find(masked.begin(), masked.end(), true) != masked.end())  // (so breaks matplotlib 3.11.2)
            support::noteRaised("operands could not be broadcast together with remapped shapes [original->remapped]: (" + n + ",)  and requested shape (" + n + ",3)");
        std::vector<double> v;
        for (std::size_t k = 0; k < shown.size(); ++k) {
            v.push_back(masked[k] ? kNan : shown[k][0]), v.push_back(masked[k] ? kNan : shown[k][1]);
            least = !some || shown[k][2] < least || std::isnan(shown[k][2]) ? shown[k][2] : least;  // (the masked ones count too)
            some = true;
        }
        c.paths.push_back(Path::make(std::move(v), codes[i] ? *codes[i] : std::vector<unsigned char>{}, artist.rc()));
    }
    return least;
}

std::vector<Vec3> faceNormals(const Points3D& faces) {
    std::vector<Vec3> out;
    out.reserve(faces.size());
    for (const auto& f : faces) {
        const std::size_t n = f.size();
        out.push_back(n == 0 ? Vec3{} : cross(minus(f[0], f[n / 3]), minus(f[n / 3], f[2 * n / 3])));
    }
    return out;
}

bool shadeFaces(std::vector<colors::Rgba>* colors, const std::vector<Vec3>& normals, const std::array<double, 3>& d) {
    std::vector<double> light;
    bool lit = false;
    for (const Vec3& given : normals) {
        const double size = length(given);
        const Vec3 n{given[0] / size, given[1] / size, given[2] / size};
        // (NumPy's product of a matrix and a vector fuses its steps in this order; that of one row does not)
        light.push_back(normals.size() == 1 ? n[0] * d[0] + n[1] * d[1] + n[2] * d[2] : std::fma(n[2], d[2], std::fma(n[0], d[0], n[1] * d[1])));
        lit = lit || !std::isnan(light.back());
    }
    if (!lit) return true;
    const std::size_t n = light.size(), given = colors->size(), made = n == 1 ? given : n;
    if (given != 1 && n != 1 && given != n) return false;
    std::vector<colors::Rgba> out;
    for (std::size_t i = 0; i < made; ++i) {
        colors::Rgba one = (*colors)[given == 1 ? 0 : i];
        const double v = std::isnan(light[n == 1 ? 0 : i]) ? 0 : light[n == 1 ? 0 : i];
        const double part = 0.3 + (v + 1) / 2 * (1 - 0.3);  // from (-1, 1) to (0.3, 1)
        for (std::size_t c = 0; c < 3; ++c) one[c] = part * one[c];
        out.push_back(one);
    }
    *colors = std::move(out);
    return true;
}

bool onOnePlane(std::vector<Vec3> points, double atol) {
    const auto unique = [](std::vector<Vec3>* v) {
        std::sort(v->begin(), v->end());
        v->erase(std::unique(v->begin(), v->end()), v->end());
    };
    points.erase(std::remove_if(points.begin(), points.end(), [](const Vec3& p) { return std::isnan(p[0]) || std::isnan(p[1]) || std::isnan(p[2]); }), points.end());
    unique(&points);
    if (points.size() <= 3) return true;
    std::vector<Vec3> along;
    for (std::size_t i = 1; i < points.size(); ++i) {
        const Vec3 v = minus(points[i], points[0]);
        const double size = length(v);
        along.push_back({v[0] / size, v[1] / size, v[2] / size});
        if (!(size < std::numeric_limits<double>::infinity())) return false;  // (a value that is not finite: nothing is close to it)
    }
    unique(&along);
    if (along.size() <= 2) return true;
    std::vector<Vec3> apart{along[0]};  // without those along the first
    for (std::size_t i = 1; i < along.size(); ++i)
        if (!(length(cross(along[0], along[i])) <= atol)) apart.push_back(along[i]);
    if (apart.size() <= 2) return true;
    Vec3 n = cross(apart[0], apart[1]);
    const double size = length(n);
    n = {n[0] / size, n[1] / size, n[2] / size};
    return std::all_of(apart.begin(), apart.end(), [&](const Vec3& v) { return std::abs(n[0] * v[0] + n[1] * v[1] + n[2] * v[2]) <= atol; });
}

}  // namespace calculate_plot::engine
