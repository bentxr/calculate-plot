// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/grid_helper_curvelinear.py and floating_axes.py.
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/grid_helper.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::engine {

using transforms::TransformPtr;

namespace {

constexpr double kPi = 3.141592653589793;
constexpr double kInf = std::numeric_limits<double>::infinity();
using Range = std::array<double, 2>;

std::array<double, 4> viewOf(Axes& axes) {
    const auto x = axes.xaxis->viewInterval(), y = axes.yaxis->viewInterval();
    return {x[0], y[0], x[1], y[1]};
}

bool closeToUnit(double v) { return 0 - 1e-10 <= v && v <= 1 + 1e-10; }

struct Placed {
    std::vector<std::array<double, 2>> at;
    std::vector<double> dx, dy;  // the angles along x and along y
};

// _value_and_jac_angle: a transform at points, and the angles of its derivatives there by differences whose steps grow until they show one
Placed withAngles(const transforms::Transform& f, const std::vector<double>& xs, const std::vector<double>& ys, Range xlim, Range ylim) {
    const std::size_t n = xs.size();
    Placed out;
    for (std::size_t i = 0; i < n; ++i) out.at.push_back(f.transform(xs[i], ys[i]));
    const double eps0 = std::sqrt(std::numeric_limits<double>::epsilon());
    const auto steps = [&](const std::vector<double>& vals, Range lim, std::vector<double>* eps, std::vector<double>* most) {
        const double lo = std::min(lim[0], lim[1]), hi = std::max(lim[0], lim[1]);
        for (const double v : vals) {
            const double below = v - lo, above = hi - v, largest = below >= above ? below : above;
            most->push_back(largest);
            eps->push_back((above >= below ? 1 : -1) * std::min(eps0, largest));
        }
    };
    std::vector<double> xeps, xmost, yeps, ymost;
    steps(xs, xlim, &xeps, &xmost), steps(ys, ylim, &yeps, &ymost);
    const auto thetas = [&](bool alongX, std::vector<double> p, const std::vector<double>& most, const std::vector<double>& q) {
        std::vector<double> theta(n, std::numeric_limits<double>::quiet_NaN());
        std::vector<bool> missing(n, true);
        for (int turn = 0; turn < 2; ++turn) {
            for (;;) {
                bool any = false, room = false, large = false;
                for (std::size_t i = 0; i < n; ++i) any = any || missing[i], room = room || std::abs(p[i]) < most[i], large = large || p[i] > 1;
                if (!any || !room || (turn == 0 && large)) break;  // (large: a degenerate derivative, move a bit along the other coordinate)
                for (std::size_t i = 0; i < n; ++i) {
                    p[i] = std::min(p[i], most[i]);
                    const double by = turn == 0 ? 0 : q[i];
                    const auto a = alongX ? f.transform(xs[i] + p[i], ys[i] + by) : f.transform(xs[i] + by, ys[i] + p[i]);
                    const auto b = alongX ? f.transform(xs[i] + 0, ys[i] + by) : f.transform(xs[i] + by, ys[i] + 0);
                    const double x = (a[0] - b[0]) / p[i], y = (a[1] - b[1]) / p[i];
                    if (missing[i] && (x != 0 || y != 0)) theta[i] = std::atan2(y, x), missing[i] = false;
                    p[i] *= 2;
                }
            }
        }
        return theta;
    };
    out.dx = thetas(true, xeps, xmost, yeps);
    out.dy = thetas(false, yeps, ymost, xeps);
    return out;
}

Path pathOf(const GridFinder::Line& line, const rc::Params& rc) {
    std::vector<double> v;
    for (const auto& p : line) v.push_back(p[0]), v.push_back(p[1]);
    return Path::make(std::move(v), {}, rc);
}

// grid_helper_curvelinear.FixedAxisArtistHelper: a side of the Axes, its ticks where the grid's lines cross it
class CurvedFixed : public AxisHelper {
public:
    CurvedFixed(CurvedGridPtr grid, const std::string& side, std::optional<int> nthTicks)
        : AxisHelper(side == "bottom" || side == "top" ? 0 : 1), grid_(std::move(grid)), base_(fixedAxisHelper(side)), side_(side), nthTicks_(nthTicks.value_or(nth_)) {}
    Path line(Axes& axes) const override { return base_->line(axes); }
    TransformPtr lineTransform(Axes& axes) const override { return base_->lineTransform(axes); }
    std::optional<LabelAt> label(Axes& axes) const override { return base_->label(axes); }
    TransformPtr labelTransform(Axes& axes) const override { return base_->labelTransform(axes); }
    TransformPtr tickTransform(Axes& axes) const override { return axes.transData; }
    void ticks(Axes& axes, std::vector<TickAt>* major, std::vector<TickAt>*) const override {
        const auto v = nth_ == 0 ? axes.yaxis->viewInterval() : axes.xaxis->viewInterval();
        std::size_t side = side_ == "left" ? 0 : side_ == "right" ? 1 : side_ == "bottom" ? 2 : 3;
        if (v[0] > v[1]) side ^= 1;  // (inverted limits: the other side)
        const auto info = grid_->finder.info(viewOf(axes));
        for (const int nth : {nthTicks_, 1 - nthTicks_})
            for (const auto& t : info[std::size_t(nth)].ticks[side]) major->push_back({t.at, t.angle, nth_ == 0 ? 0.0 : 90.0, nth == nthTicks_ ? t.label : ""});
    }

private:
    CurvedGridPtr grid_;
    std::shared_ptr<AxisHelper> base_;
    std::string side_;
    int nthTicks_;
};

// grid_helper_curvelinear.FloatingAxisArtistHelper: a line of the grid; and, with a side, floating_axes.FixedAxisArtistHelper: an
// edge of the grid's range
class CurvedFloating : public AxisHelper {
public:
    CurvedFloating(CurvedGridPtr grid, int nth, double value, std::string side) : AxisHelper(nth), grid_(std::move(grid)), value_(value), side_(std::move(side)) {}
    bool setExtremes(double lo, double hi) override {
        if (!side_.empty()) return false;  // (matplotlib's takes them and does not look at them)
        return limits_ = {lo, hi}, true;
    }
    Path line(Axes& axes) const override {
        const auto b = extremes(axes);
        if (side_.empty()) return pathOf(grid_->finder.lines(nth_, {value_}, b)[0], axes.rc());
        const std::size_t i = side_ == "left" || side_ == "bottom" ? 0 : 1;
        return pathOf(grid_->finder.lines(nth_, {b[std::size_t(nth_) + 2 * i]}, b)[0], axes.rc());
    }
    TransformPtr lineTransform(Axes& axes) const override { return axes.transData; }
    TransformPtr labelTransform(Axes&) const override { return std::make_shared<transforms::Affine2D>(); }
    TransformPtr tickTransform(Axes&) const override { return std::make_shared<transforms::IdentityTransform>(); }
    std::optional<LabelAt> label(Axes& axes) const override {
        const auto b = extremes(axes);
        const double x = nth_ == 0 ? value_ : (b[0] + b[2]) / 2, y = nth_ == 0 ? (b[1] + b[3]) / 2 : value_;
        const Placed at = withAngles(*toPixels(axes), {x}, {y}, {b[0], b[2]}, {b[1], b[3]});
        const auto p = axes.transAxes->inverted()->transform(at.at[0][0], at.at[0][1]);
        if (!(0 <= p[0] && p[0] <= 1 && 0 <= p[1] && p[1] <= 1)) return std::nullopt;
        return LabelAt{at.at[0], (nth_ == 0 ? at.dy : at.dx)[0] * (180.0 / kPi)};
    }
    void ticks(Axes& axes, std::vector<TickAt>* major, std::vector<TickAt>*) const override {
        const auto b = extremes(axes);
        const std::size_t other = std::size_t(1 - nth_);
        const GridLevels levels = grid_->finder.locator[other](b[other], b[other + 2]);
        const std::vector<std::string> all = grid_->labels(int(other), levels);
        const std::vector<double> values = levels.values();
        const Range none{-kInf, kInf};
        Range own = none, along = limits_;
        if (!side_.empty()) {
            own = {std::min(b[std::size_t(nth_)], b[std::size_t(nth_) + 2]), std::max(b[std::size_t(nth_)], b[std::size_t(nth_) + 2])};
            along = {std::min(b[other], b[other + 2]), std::max(b[other], b[other + 2])};
        }
        std::vector<double> kept;
        std::vector<std::string> labels;
        for (std::size_t i = 0; i < values.size(); ++i)
            if (along[0] <= values[i] && values[i] <= along[1]) kept.push_back(values[i]), labels.push_back(all[i]);
        const std::vector<double> fixed(kept.size(), value_);
        // (matplotlib gives the extremes of a floating axis as bounds of y, whichever coordinate they are of)
        const Placed at = nth_ == 0 ? withAngles(*toPixels(axes), fixed, kept, own, along)
                                    : withAngles(*toPixels(axes), kept, fixed, side_.empty() ? none : along, side_.empty() ? limits_ : own);
        const TransformPtr toAxes = axes.transAxes->inverted();
        for (std::size_t i = 0; i < kept.size(); ++i) {
            const auto p = toAxes->transform(at.at[i][0], at.at[i][1]);
            if (closeToUnit(p[0]) && closeToUnit(p[1])) major->push_back({at.at[i], (nth_ == 0 ? at.dx : at.dy)[i] * (180.0 / kPi), (nth_ == 0 ? at.dy : at.dx)[i] * (180.0 / kPi), labels[i]});
        }
    }

private:
    std::array<double, 4> extremes(Axes& axes) const {  // those of the grid, and of the other coordinate no more than set_extremes says
        auto b = grid_->extremes(axes);
        double &lo = b[std::size_t(1 - nth_)], &hi = b[std::size_t(1 - nth_) + 2];
        if (side_.empty()) lo = lo > limits_[0] ? lo : limits_[0], hi = hi < limits_[1] ? hi : limits_[1];
        return b;
    }
    Range limits_{-kInf, kInf};
    TransformPtr toPixels(Axes& axes) const { return transforms::compose(grid_->finder.transform, axes.transData); }
    CurvedGridPtr grid_;
    double value_;
    std::string side_;
};

}  // namespace

std::array<double, 4> CurvedGrid::extremes(Axes& axes) const { return range ? *range : finder.extremes(*finder.transform->inverted(), viewOf(axes)); }

std::vector<std::string> CurvedGrid::labels(int nth, const GridLevels& levels) const { return finder.formatter[nth](levels.factor, levels.levels, levels.integers); }

std::vector<GridFinder::Line> CurvedGrid::gridLines(Axes& axes, const std::string& axis) const {
    const auto b = extremes(axes);
    std::vector<GridFinder::Line> out;
    for (int nth = 0; nth < 2; ++nth) {
        if (axis == (nth == 0 ? "y" : "x")) continue;
        const std::size_t i = std::size_t(nth);
        std::vector<double> values = finder.locator[nth](b[i], b[i + 2]).values();
        if (range) values.erase(std::remove_if(values.begin(), values.end(), [&](double v) { return !(b[i] < v && v < b[i + 2]); }), values.end());
        for (auto& line : finder.lines(nth, values, b)) out.push_back(std::move(line));
    }
    return out;
}

std::shared_ptr<AxisHelper> curvedFixedHelper(CurvedGridPtr grid, const std::string& side, std::optional<int> nthTicks) {
    if (!grid->range) return std::make_shared<CurvedFixed>(std::move(grid), side, nthTicks);
    const auto b = *grid->range;
    const int nth = side == "left" || side == "right" ? 0 : 1;
    const double value = b[std::size_t(nth) + (side == "right" || side == "top" ? 2 : 0)];
    return std::make_shared<CurvedFloating>(std::move(grid), nth, value, side);
}

std::shared_ptr<AxisHelper> curvedFloatingHelper(CurvedGridPtr grid, int nth, double value) { return std::make_shared<CurvedFloating>(std::move(grid), nth, value, ""); }

}  // namespace calculate_plot::engine
