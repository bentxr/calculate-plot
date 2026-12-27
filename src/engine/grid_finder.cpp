// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/grid_finder.py and angle_helper.py.
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/grid_finder.hpp"

#include "support/pynum.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace calculate_plot::engine {

namespace {

constexpr double kPi = 3.141592653589793;
constexpr std::size_t kMostLevels = 1000000;  // (more could not be drawn)

struct Step {
    double step, factor;
};

// np.searchsorted among the limits of seconds, of minutes and of whole units
Step chooseStep(double dv, const std::vector<double>& minsecLimits, const std::vector<double>& minsecSteps, const std::vector<double>& limits, const std::vector<double>& steps) {
    std::vector<double> all, step, factor;
    for (const double by : {3600.0, 60.0})
        for (std::size_t i = 0; i < minsecLimits.size(); ++i) all.push_back(minsecLimits[i] / by), step.push_back(minsecSteps[i]), factor.push_back(by);
    for (std::size_t i = 0; i < limits.size(); ++i) all.push_back(limits[i]), step.push_back(steps[i]), factor.push_back(1);
    const std::size_t n = std::isnan(dv) ? all.size() : std::size_t(std::lower_bound(all.begin(), all.end(), dv) - all.begin());
    if (n == all.size()) return support::noteRaised("list index out of range"), Step{1, 1};
    return {step[n], factor[n]};
}

Step stepOf(AngleUnit unit, double dv) {
    if (unit == AngleUnit::Hours)
        return chooseStep(dv, {1.5, 2.5, 3.5, 4.5, 5.5, 8, 11, 14, 18, 25, 45}, {1, 2, 3, 4, 5, 6, 10, 12, 15, 20, 30}, {1.5, 2.5, 3.5, 5, 7, 10, 15, 21, 36}, {1, 2, 3, 4, 6, 8, 12, 18, 24});
    return chooseStep(dv, {1.5, 2.5, 3.5, 8, 11, 18, 25, 45}, {1, 2, 3, 5, 10, 15, 20, 30}, {1.5, 3, 7, 13, 20, 40, 70, 120, 270, 520}, {1, 2, 5, 10, 15, 30, 45, 90, 180, 360});
}

Step subStep(double dv) {  // select_step_sub
    if (!(dv > 0)) return support::noteRaised("expected a positive input"), Step{1, 1};
    const double tmp = std::pow(10., std::trunc(std::log10(dv)) - 1.);
    const double factor = 1. / tmp;
    if (1.5 * tmp >= dv) return {1, factor};
    if (3. * tmp >= dv) return {2, factor};
    if (7. * tmp >= dv) return {5, factor};
    return {1, 0.1 * factor};
}

GridLevels selectStep(AngleUnit unit, double v1, double v2, double nv, bool includeLast, double threshold) {
    if (v1 > v2) std::swap(v1, v2);
    const double dv = (v2 - v1) / nv, cycle = unit == AngleUnit::Hours ? 24. : 360.;
    Step s{};
    if (dv > 1 / threshold) s = stepOf(unit, dv);
    else s = subStep(dv * threshold), s.factor = s.factor * threshold;
    GridLevels out;
    out.factor = s.factor, out.integers = true;
    const double first = std::floor(v1 * s.factor / s.step), stop = std::ceil(v2 * s.factor / s.step) + 0.5, count = std::ceil(stop - first);
    if (!(count <= double(kMostLevels))) return support::noteRaised("too many levels of a grid"), out;
    for (double i = 0; i < count; ++i) out.levels.push_back((first + i) * s.step);
    if (!out.levels.empty() && s.factor == 1. && out.levels.back() >= out.levels.front() + cycle) {  // a whole turn
        const int n = int(cycle / s.step) + (includeLast ? 1 : 0);
        const double from = out.levels.front();
        out.levels.clear();
        for (int i = 0; i < n; ++i) out.levels.push_back(from + i * s.step);
    }
    return out;
}

double floorDivide(double a, double b) {  // a // b of positive numbers
    const double mod = std::fmod(a, b);
    const double div = (a - mod) / b;
    double down = std::floor(div);
    if (div - down > 0.5) down += 1;
    return down;
}

std::string format(const char* pattern, long long n) {
    char text[40];
    std::snprintf(text, sizeof text, pattern, n);
    return text;
}

std::vector<std::string> angleLabels(AngleUnit unit, double factor, std::vector<double> values, bool integers) {
    if (values.empty()) return {};
    const bool hours = unit == AngleUnit::Hours;
    if (hours) {
        for (double& v : values) v = v / 15;
        integers = false;
    }
    const std::string deg = hours ? "^\\mathrm{h}" : "^{\\circ}", min = hours ? "^\\mathrm{m}" : "^{\\prime}", sec = hours ? "^\\mathrm{s}" : "^{\\prime\\prime}";
    // _get_number_fraction
    int fraction = -1;
    for (const double threshold : {1., 60., 3600.}) {
        if (factor <= threshold) break;
        const double d = floorDivide(factor, threshold);
        const int log = int(std::floor(std::log10(d)));
        if (std::pow(10., log) == d && d != 1) {
            fraction = log, factor = floorDivide(factor, std::pow(10., log));
            break;
        }
    }
    const std::size_t n = values.size();
    std::vector<double> sign(n);
    std::vector<std::string> signs(n), fractions(n), out(n);
    for (std::size_t i = 0; i < n; ++i) {
        sign[i] = values[i] > 0 ? 1 : values[i] < 0 ? -1 : 0;
        signs[i] = values[i] < 0 ? "-" : "";
        values[i] = std::abs(values[i]);
        if (fraction >= 0) {
            const double by = std::pow(10., fraction), rest = std::fmod(values[i], by);
            values[i] = floorDivide(values[i], by);
            fractions[i] = format("%lld", (long long)rest);
            if (int(fractions[i].size()) < fraction) fractions[i].insert(0, std::size_t(fraction) - fractions[i].size(), '0');
            fractions[i] = "." + fractions[i];
        }
    }
    if (factor == 1) {
        for (std::size_t i = 0; i < n; ++i) out[i] = "$" + format("%lld", (long long)(sign[i] * std::trunc(values[i]))) + fractions[i] + deg + "$";
    } else if (factor == 60) {
        for (std::size_t i = 0; i < n; ++i)
            out[i] = "$" + signs[i] + format("%lld", (long long)floorDivide(values[i], 60)) + deg + "\\," + format("%02lld", (long long)std::fmod(values[i], 60)) + fractions[i] + min + "$";
    } else if (factor == 3600) {
        const bool backwards = sign.back() == -1;  // (the fractions stay in their order, as matplotlib's do)
        if (backwards) std::reverse(values.begin(), values.end()), std::reverse(signs.begin(), signs.end());
        std::string before;
        for (std::size_t i = 0; i < n; ++i) {
            const double rest = std::fmod(values[i], 3600);
            const std::string big = "$" + signs[i] + format("%lld", (long long)floorDivide(values[i], 3600)) + deg + "\\," + format("%02lld", (long long)floorDivide(rest, 60)) + min + "\\,";
            const std::string small = format("%02lld", (long long)std::fmod(rest, 60)) + fractions[i] + sec + "$";
            out[i] = (big != before ? big : "$" + signs[i]) + small;
            before = big;
        }
        if (backwards) std::reverse(out.begin(), out.end());
    } else {
        for (std::size_t i = 0; i < n; ++i) {
            const double v = sign[i] * values[i];
            out[i] = "$" + (integers ? format("%lld", (long long)v) : support::pythonRepr(v)) + "^{\\circ}$";
        }
    }
    return out;
}

// Bbox.expanded(sw, sh)
std::array<double, 4> expanded(const std::array<double, 4>& b, double sw, double sh) {
    const double width = b[2] - b[0], height = b[3] - b[1], dw = (sw * width - width) / 2.0, dh = (sh * height - height) / 2.0;
    return {b[0] - dw, b[1] - dh, b[2] + dw, b[3] + dh};
}

std::vector<std::array<double, 2>> across(const transforms::Transform& t, const std::array<double, 4>& box, int nx, int ny) {
    std::vector<std::array<double, 2>> out;
    const std::vector<double> xs = evenly(box[0], box[2], nx);
    for (const double y : evenly(box[1], box[3], ny))
        for (const double x : xs) out.push_back(t.transform(x, y));
    return out;
}

std::array<double, 4> around(const std::vector<std::array<double, 2>>& points) {  // the finite ones
    const double inf = std::numeric_limits<double>::infinity();
    std::array<double, 4> b{inf, inf, -inf, -inf};
    for (const auto& p : points) {
        if (!std::isfinite(p[0]) || !std::isfinite(p[1])) continue;
        b = {std::min(b[0], p[0]), std::min(b[1], p[1]), std::max(b[2], p[0]), std::max(b[3], p[1])};
    }
    return b;
}

// Transform.transform: an affine part that is the identity leaves the points as they are, -0.0 among them
std::array<double, 2> through(const transforms::Transform& t, double x, double y) {
    const auto p = t.transformNonAffine(x, y);
    const transforms::Matrix m = t.matrix();
    const bool same = m.sx == 1 && m.sy == 1 && m.shx == 0 && m.shy == 0 && m.tx == 0 && m.ty == 0;
    return same ? p : transforms::apply(m, p[0], p[1]);
}

// _find_line_box_crossings: where a line crosses the left, right, bottom and top of a box, and at which angle
std::array<std::vector<std::pair<std::array<double, 2>, double>>, 4> crossings(const GridFinder::Line& line, const std::array<double, 4>& box) {
    std::array<std::vector<std::pair<std::array<double, 2>, double>>, 4> out;
    for (std::size_t side = 0; side < 4; ++side) {
        const std::size_t u = side / 2, v = 1 - u;
        const bool low = side % 2 == 0;
        const double u0 = low ? std::min(box[u], box[u + 2]) : std::max(box[u], box[u + 2]), vmin = std::min(box[v], box[v + 2]), vmax = std::max(box[v], box[v + 2]);
        const auto inside = [&](const std::array<double, 2>& p) { return low ? p[u] > u0 : p[u] < u0; };
        for (std::size_t i = 0; i + 1 < line.size(); ++i) {
            const auto &a = line[i], &b = line[i + 1];
            if (inside(a) == inside(b)) continue;
            const double at = a[v] + (u0 - a[u]) * (b[v] - a[v]) / (b[u] - a[u]);
            if (!(vmin <= at && at <= vmax)) continue;
            std::array<double, 2> p{};
            p[u] = u0, p[v] = at;
            out[side].push_back({p, std::atan2(b[1] - a[1], b[0] - a[0]) * (180.0 / kPi)});
        }
    }
    return out;
}

}  // namespace

std::array<double, 2> FunctionPairTransform::transformNonAffine(double x, double y) const {
    std::array<double, 2> out{};
    const std::vector<double> ys{y};
    for (std::size_t i = 0; i < 2; ++i) {
        std::vector<double> value;
        std::string error;
        if (forward_[i]->apply({x}, &value, &error, false, &ys)) out[i] = value[0];
        else support::noteRaised(error);
    }
    return out;
}

std::vector<double> evenly(double start, double stop, int num) {
    std::vector<double> out;
    const double delta = stop - start, step = delta / (num - 1);
    for (int i = 0; i < num; ++i) out.push_back(num == 1 ? start : step == 0 ? i / double(num - 1) * delta + start : i * step + start);
    if (num > 1) out.back() = stop;
    return out;
}

std::vector<double> GridLevels::values() const {
    std::vector<double> out;
    for (const double l : levels) out.push_back(l / factor);
    return out;
}

GridLocator gridMaxNLocator(axes::MaxNLocator locator) {
    return [locator](double v1, double v2) { return GridLevels{locator.tickValues(v1, v2), 1, false}; };
}

GridLocator gridFixedLocator(std::vector<double> locs) {
    return [locs = std::move(locs)](double v1, double v2) {
        if (v2 < v1) std::swap(v1, v2);
        GridLevels out;
        for (const double l : locs)
            if (v1 <= l && l <= v2) out.levels.push_back(l);
        return out;
    };
}

GridLocator angleLocator(AngleUnit unit, double nbins, bool includeLast, double threshold) {
    return [=](double v1, double v2) {
        if (unit == AngleUnit::Degrees) return selectStep(unit, v1, v2, nbins, includeLast, threshold);
        GridLevels out = selectStep(unit, v1 / 15, v2 / 15, nbins, includeLast, threshold);
        for (double& l : out.levels) l *= 15;
        return out;
    };
}

GridFormatter prettyFormatter(axes::ScalarFormatter::Settings settings) {
    return [settings](double, const std::vector<double>& levels, bool) {
        axes::ScalarFormatter f(settings);
        f.setViewInterval(0, 1);  // (a dummy axis')
        f.setLocs(levels);
        std::vector<std::string> out;
        for (const double l : levels) out.push_back(f(l));
        return out;
    };
}

GridFormatter dictFormatter(std::vector<std::pair<double, std::string>> labels, GridFormatter fallback) {
    return [labels = std::move(labels), fallback = std::move(fallback)](double factor, const std::vector<double>& levels, bool integers) {
        std::vector<std::string> out = fallback ? fallback(factor, levels, integers) : std::vector<std::string>(levels.size());
        for (std::size_t i = 0; i < levels.size(); ++i)
            for (const auto& [level, label] : labels)
                if (level == levels[i]) out[i] = label;
        return out;
    };
}

GridFormatter angleFormatter(AngleUnit unit) {
    return [unit](double factor, const std::vector<double>& levels, bool integers) { return angleLabels(unit, factor, levels, integers); };
}

ExtremeFinder simpleExtremes(int nx, int ny) {
    return [=](const transforms::Transform& inverse, const std::array<double, 4>& box) { return expanded(around(across(inverse, box, nx, ny)), 1 + 2. / nx, 1 + 2. / ny); };
}

ExtremeFinder cycleExtremes(int nx, int ny, const CycleLimits& limits) {
    return [=](const transforms::Transform& inverse, const std::array<double, 4>& box) {
        auto points = across(inverse, box, nx, ny);
        for (std::size_t c = 0; c < 2; ++c) {
            if (!(c == 0 ? limits.lonCycle : limits.latCycle)) continue;
            double least = std::numeric_limits<double>::quiet_NaN();  // nanmin
            for (const auto& p : points) least = std::fmin(least, p[c]);
            for (auto& p : points) p[c] -= 360. * (p[c] - least > 180. ? 1 : 0);
        }
        auto b = expanded(around(points), 1 + 2. / nx, 1 + 2. / ny);
        if (limits.lonCycle && *limits.lonCycle != 0) b[2] = std::min(b[2], b[0] + *limits.lonCycle);
        if (limits.latCycle && *limits.latCycle != 0) b[3] = std::min(b[3], b[1] + *limits.latCycle);
        if (limits.lonMinMax) b[0] = std::max((*limits.lonMinMax)[0], b[0]), b[2] = std::min((*limits.lonMinMax)[1], b[2]);
        if (limits.latMinMax) b[1] = std::max((*limits.latMinMax)[0], b[1]), b[3] = std::min((*limits.latMinMax)[1], b[3]);
        return b;
    };
}

std::vector<GridFinder::Line> GridFinder::lines(int nth, const std::vector<double>& values, const std::array<double, 4>& range) const {
    const std::vector<double> along = nth == 0 ? evenly(range[1], range[3], 100) : evenly(range[0], range[2], 100);
    std::vector<Line> out;
    for (const double v : values) {
        Line line;
        for (const double a : along) line.push_back(through(*transform, nth == 0 ? v : a, nth == 0 ? a : v));
        out.push_back(std::move(line));
    }
    return out;
}

std::array<GridFinder::Info, 2> GridFinder::info(const std::array<double, 4>& box) const {
    const auto range = extremes(*transform->inverted(), box);
    std::array<Info, 2> out;
    const auto wide = expanded(box, 1 + 2e-10, 1 + 2e-10);
    const GridLevels levels[2] = {locator[0](range[0], range[2]), locator[1](range[1], range[3])};
    for (int nth = 0; nth < 2; ++nth) {
        const std::vector<double> values = levels[nth].values();
        Info& info = out[std::size_t(nth)];
        info.lines = lines(nth, values, range);
        for (std::size_t i = 0; i < info.lines.size(); ++i) {
            const auto found = crossings(info.lines[i], wide);
            for (std::size_t side = 0; side < 4; ++side)
                for (const auto& [at, angle] : found[side]) info.ticks[side].push_back({levels[nth].levels[i], at, angle, ""});
        }
        for (auto& ticks : info.ticks) {
            std::vector<double> of;
            for (const Tick& t : ticks) of.push_back(t.level);
            const auto labels = formatter[nth](levels[nth].factor, of, levels[nth].integers);
            for (std::size_t i = 0; i < ticks.size(); ++i) ticks[i].label = labels[i];
        }
    }
    return out;
}

}  // namespace calculate_plot::engine
