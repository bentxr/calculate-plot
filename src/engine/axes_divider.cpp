// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axes_grid1/axes_size.py (Fixed, Scaled, AxesX, AxesY, MaxWidth, MaxHeight,
// Fraction, Add, from_any, _AxesDecorationsSize) and axes_divider.py (Divider, SubplotDivider, AxesDivider, HBoxDivider, VBoxDivider).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/axes_divider.hpp"

#include "engine/axes.hpp"
#include "engine/figure.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::engine {

namespace {

using Pair = DividerSize::Pair;
using Box = std::array<double, 4>;  // x0, y0, x1, y1

SizePtr size(std::function<Pair(Renderer*)> get) { return std::make_shared<DividerSize>(DividerSize{std::move(get)}); }

std::vector<Pair> sizesOf(const std::vector<SizePtr>& of, Renderer* renderer) {
    std::vector<Pair> out;
    for (const SizePtr& s : of) out.push_back(s->get(renderer));
    return out;
}

Pair sumOfAll(const std::vector<Pair>& sizes) {
    Pair out{0, 0};
    for (const Pair& s : sizes) out[0] += s[0], out[1] += s[1];
    return out;
}

// _calc_k: how large the relative parts are for all to take `total`
double factorOf(const std::vector<Pair>& sizes, double total) {
    const Pair sum = sumOfAll(sizes);
    return sum[0] != 0 ? (total - sum[1]) / sum[0] : 0;
}

// _calc_offsets
std::vector<double> offsetsOf(const std::vector<Pair>& sizes, double k) {
    std::vector<double> out{0};
    for (const Pair& s : sizes) out.push_back(out.back() + (s[0] * k + s[1]));
    return out;
}

Box fromBounds(double x, double y, double w, double h) { return {x, y, x + w, y + h}; }

// Bbox.anchored(anchor, container).p0
std::array<double, 2> anchoredCorner(const Box& b, const std::array<double, 2>& c, const Box& in) {
    const auto at = [&](std::size_t i) { return b[i] + ((in[i] + c[i] * ((in[i + 2] - in[i]) - (b[i + 2] - b[i]))) - b[i]); };
    return {at(0), at(1)};
}

double at(const std::vector<double>& v, int i) { return v[std::size_t(i)]; }

// np.linalg.solve; false: the matrix is singular
bool solve(std::vector<std::vector<double>> a, std::vector<double>* b) {
    const std::size_t n = b->size();
    for (std::size_t k = 0; k < n; ++k) {
        std::size_t p = k;
        for (std::size_t i = k + 1; i < n; ++i)
            if (std::fabs(a[i][k]) > std::fabs(a[p][k])) p = i;
        if (a[p][k] == 0) return false;
        std::swap(a[p], a[k]), std::swap((*b)[p], (*b)[k]);
        const double r = 1 / a[k][k];
        for (std::size_t i = k + 1; i < n; ++i) {
            const double l = a[i][k] * r;
            for (std::size_t j = k + 1; j < n; ++j) a[i][j] -= l * a[k][j];
            (*b)[i] -= l * (*b)[k];
        }
    }
    for (std::size_t k = n; k-- > 0;) {
        (*b)[k] /= a[k][k];
        for (std::size_t i = 0; i < k; ++i) (*b)[i] -= a[i][k] * (*b)[k];
    }
    return true;
}

// _locate of the box dividers: along the summed sizes, all as high as each other
struct Boxed {
    double x0, y0;
    std::vector<double> offsets;
    double height;
};
Boxed boxed(const std::array<double, 4>& p, const std::vector<Pair>& summed, const std::vector<Pair>& equal, double figW, double figH, const std::array<double, 2>& anchor) {
    const double total = figW * p[2], most = figH * p[3];
    const std::size_t n = equal.size();
    std::vector<std::vector<double>> a(n + 1, std::vector<double>(n + 1));
    std::vector<double> b(n + 1);
    for (std::size_t i = 0; i < n; ++i) a[i][i] = equal[i][0], a[i][n] = -1, a[n][i] = summed[i][0], b[i] = -equal[i][1];
    b[n] = total - sumOfAll(summed)[1];
    if (!solve(std::move(a), &b)) support::noteRaised("Singular matrix"), b.assign(n + 1, 0);
    std::vector<double> k(b.begin(), b.end() - 1);
    if (b[n] > most)
        for (std::size_t i = 0; i < n; ++i) k[i] = (most - equal[i][1]) / equal[i][0];
    Boxed out{0, 0, {0}, 0};
    for (std::size_t i = 0; i < n; ++i) out.offsets.push_back(out.offsets.back() + (summed[i][0] * k[i] + summed[i][1]));
    const double w = (out.offsets.back() - out.offsets.front()) / figW;
    out.height = (k[0] * equal[0][0] + equal[0][1]) / figH;
    const auto corner = anchoredCorner(fromBounds(p[0], p[1], w, out.height), anchor, fromBounds(p[0], p[1], p[2], p[3]));
    out.x0 = corner[0], out.y0 = corner[1];
    return out;
}

}  // namespace

SizePtr fixedSize(double inches) { return size([inches](Renderer*) { return Pair{0, inches}; }); }
SizePtr scaledSize(double part) { return size([part](Renderer*) { return Pair{part, 0}; }); }
SizePtr sumOf(SizePtr a, SizePtr b) {
    return size([a = std::move(a), b = std::move(b)](Renderer* r) {
        const Pair p = a->get(r), q = b->get(r);
        return Pair{p[0] + q[0], p[1] + q[1]};
    });
}

SizePtr axesSize(Axes& axes, bool x, std::optional<double> aspect, Axes* reference) {
    return size([&axes, x, aspect, reference](Renderer*) {
        const auto v = (x ? axes.xaxis : axes.yaxis)->viewInterval();
        const auto of = [](const Axes& a) { return a.aspect.value_or(1.0); };  // _get_axes_aspect
        const double by = aspect ? *aspect : x ? of(*reference) / of(axes) : of(axes);
        return Pair{std::fabs(v[1] - v[0]) * by, 0};
    });
}

SizePtr fractionOf(double fraction, SizePtr reference) {
    return size([fraction, reference = std::move(reference)](Renderer* r) {
        if (!reference) return Pair{fraction, 0};
        const Pair p = reference->get(r);
        return Pair{p[0] * fraction, p[1] * fraction};
    });
}

void AxesDivider::appendSize(Side side, SizePtr given) {
    auto& along = side == Side::Left || side == Side::Right ? horizontal : vertical;
    if (side == Side::Right || side == Side::Top) return along.push_back(std::move(given));
    along.insert(along.begin(), std::move(given));
    ++(side == Side::Left ? xref_ : yref_);
}

AxesDivider::Cell AxesDivider::cell(int x, int y, std::optional<int> x1, std::optional<int> y1) const {
    return {x - xref_, y - yref_, x1.value_or(x + 1) - xref_, y1.value_or(y + 1) - yref_};
}

std::array<double, 4> AxesDivider::locate(const Cell& cell, Renderer* renderer) const {
    // (the lists may have been changed since the cell was named)
    const auto within = [](int i, std::size_t sizes) { return i >= -1 && i <= int(sizes); };
    const bool across = kind_ != Kind::VBox, up = kind_ != Kind::HBox;
    if ((across && (!within(cell.x + xref_, horizontal.size()) || !within(cell.x1 + xref_, horizontal.size()))) ||
        (up && (!within(cell.y + yref_, vertical.size()) || !within(cell.y1 + yref_, vertical.size()))))
        return support::noteRaised("a divider's cell is outside its sizes"), std::array<double, 4>{0, 0, 1, 1};
    if (kind_ != Kind::Cells && (horizontal.empty() || horizontal.size() != vertical.size()))
        return support::noteRaised("a box divider needs as many horizontal as vertical sizes"), std::array<double, 4>{0, 0, 1, 1};
    // (an end of -1 is the last offset, as Python counts)
    const auto end = [](int i, std::size_t sizes) { return i < 0 ? int(sizes) : i; };
    const int nx = cell.x + xref_, nx1 = end(cell.x1 + xref_, horizontal.size()), ny = cell.y + yref_, ny1 = end(cell.y1 + yref_, vertical.size());
    const auto f = figure_.bbox->points();
    const double figW = (f[2] - f[0]) / figure_.dpi, figH = (f[3] - f[1]) / figure_.dpi;
    const std::array<double, 4> p = position();
    const std::vector<Pair> h = sizesOf(horizontal, renderer), v = sizesOf(vertical, renderer);
    if (kind_ == Kind::HBox) {
        const Boxed b = boxed(p, h, v, figW, figH, anchor);
        return fromBounds(b.x0 + at(b.offsets, nx) / figW, b.y0, (at(b.offsets, nx1) - at(b.offsets, nx)) / figW, b.height);
    }
    if (kind_ == Kind::VBox) {  // (matplotlib gives the anchor as it is, also here where x and y have changed places)
        const Boxed b = boxed({p[1], p[0], p[3], p[2]}, v, h, figH, figW, anchor);
        return fromBounds(b.y0, b.x0 + at(b.offsets, ny) / figH, b.height, (at(b.offsets, ny1) - at(b.offsets, ny)) / figH);
    }
    double kx = factorOf(h, figW * p[2]), ky = factorOf(v, figH * p[3]), x0 = p[0], y0 = p[1];
    const bool aspect = keepsAspect && keepsAspect();
    if (aspect) kx = ky = ky < kx ? ky : kx;  // (Python's min)
    const std::vector<double> ox = offsetsOf(h, kx), oy = offsetsOf(v, ky);
    if (aspect) {
        const auto corner = anchoredCorner(fromBounds(p[0], p[1], (ox.back() - ox.front()) / figW, (oy.back() - oy.front()) / figH), anchor, fromBounds(p[0], p[1], p[2], p[3]));
        x0 = corner[0], y0 = corner[1];
    }
    return fromBounds(x0 + at(ox, nx) / figW, y0 + at(oy, ny) / figH, (at(ox, nx1) - at(ox, nx)) / figW, (at(oy, ny1) - at(oy, ny)) / figH);
}

}  // namespace calculate_plot::engine
