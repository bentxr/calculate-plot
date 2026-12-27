// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/art3d.py (Text3D, Line3D, Path3DCollection, _zalpha, _get_data_scale).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/artist3d.hpp"

#include "engine/axes3d.hpp"
#include "engine/collections.hpp"
#include "engine/lines.hpp"
#include "engine/text.hpp"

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

void Markers3D::shade(const Artist& artist, std::vector<colors::Rgba>* colors) const {
    std::vector<colors::Rgba>& all = *colors;
    std::optional<double> alpha = artist.alpha;
    std::vector<double> alphas;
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

}  // namespace calculate_plot::engine
