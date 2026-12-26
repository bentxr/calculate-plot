// Derived from Matplotlib 3.11.2: lib/matplotlib/ticker.py (LinearLocator, MultipleLocator, IndexLocator,
// AsinhLocator, EngFormatter, PercentFormatter).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "axes/more_tickers.hpp"

#include "support/histogram.hpp"
#include "support/log10.hpp"
#include "support/pylambda.hpp"
#include "support/pynum.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <tuple>

namespace calculate_plot::axes {

namespace {

constexpr double kMostTicks = 1e6;  // more are not made: matplotlib only warns from a thousand on, and runs out of memory

bool tooMany(double count) {
    if (count <= kMostTicks) return false;
    support::noteRaised("a locator that makes more than a million ticks is not supported");
    return true;
}

// _Edge_integer(step, 0): the largest n with n * step <= x, the smallest with n * step >= x, whatever the rounding
constexpr double kClose = 1e-10;
double edgeBelow(double x, double step) {
    const auto [d, m] = support::divmod(x, step);
    return std::fabs(m / step - 1) < kClose ? d + 1 : d;
}
double edgeAbove(double x, double step) {
    const auto [d, m] = support::divmod(x, step);
    return std::fabs(m / step - 0) < kClose ? d : d + 1;
}

}  // namespace

std::vector<double> LinearLocator::tickValues(double vmin, double vmax) const {
    std::tie(vmin, vmax) = nonsingular(vmin, vmax, 0.05);
    if (numticks <= 0 || tooMany(numticks)) return {};
    return support::npLinspace(vmin, vmax, numticks);
}

std::pair<double, double> LinearLocator::viewLimits(double vmin, double vmax, bool roundNumbers) const {
    if (vmax < vmin) std::swap(vmin, vmax);
    if (vmin == vmax) vmin -= 1, vmax += 1;
    if (roundNumbers) {
        const double steps = std::max(numticks - 1, 1);
        if (steps == 1) return support::noteRaised("division by zero"), std::pair<double, double>{vmin, vmax};  // ZeroDivisionError
        auto [exponent, remainder] = support::divmod(support::log10(vmax - vmin), support::log10(steps));
        exponent -= remainder < 0.5;
        const double scale = std::pow(steps, -exponent);
        vmin = std::floor(scale * vmin) / scale;
        vmax = std::ceil(scale * vmax) / scale;
    }
    return nonsingular(vmin, vmax);
}

std::vector<double> MultipleLocator::tickValues(double vmin, double vmax) const {
    if (vmax < vmin) std::swap(vmin, vmax);
    vmin -= offset;
    vmax -= offset;
    vmin = edgeAbove(vmin, base) * base;
    const double n = support::divmod(vmax - vmin + 0.001 * base, base).first;
    std::vector<double> locs;
    if (!std::isfinite(n) || tooMany(n + 3)) return locs;
    for (double i = 0; i < n + 3; i += 1) locs.push_back(vmin - base + i * base + offset);
    return locs;
}

std::pair<double, double> MultipleLocator::viewLimits(double dmin, double dmax, bool roundNumbers) const {
    double vmin = dmin, vmax = dmax;
    if (roundNumbers) {
        vmin = edgeBelow(dmin - offset, base) * base + offset;
        vmax = edgeAbove(dmax - offset, base) * base + offset;
        if (vmin == vmax) vmin -= 1, vmax += 1;
    }
    return nonsingular(vmin, vmax);
}

std::vector<double> IndexLocator::tickValues(double dmin, double dmax) const {
    // np.arange(dmin + offset, dmax + 1e-12, base)
    const double start = dmin + offset, stop = dmax + 1e-12;
    const double count = std::ceil((stop - start) / base);
    std::vector<double> out;
    if (!(count > 0) || tooMany(count)) return out;
    const double delta = (start + base) - start;  // (NumPy fills from the first two values)
    for (double i = 0; i < count; ++i) out.push_back(i == 0 ? start : i == 1 ? start + base : start + i * delta);
    return out;
}

std::vector<double> AsinhLocator::operator()(double vmin, double vmax) const {
    if (vmin * vmax < 0 && std::fabs(1 + vmax / vmin) < symthresh) {  // symmetric-ish: exactly so
        const double bound = std::max(std::fabs(vmin), std::fabs(vmax));
        return tickValues(-bound, bound);
    }
    return tickValues(vmin, vmax);
}

std::vector<double> AsinhLocator::tickValues(double vmin, double vmax) const {
    static const auto arcsinh = support::numpyFunction("arcsinh"), sinh = support::numpyFunction("sinh"), log = support::numpyFunction("log");
    if (tooMany(numticks)) return {};
    const double ymin = linearWidth * arcsinh(vmin / linearWidth), ymax = linearWidth * arcsinh(vmax / linearWidth);
    std::vector<double> ys = support::npLinspace(ymin, ymax, numticks);
    if (ymin * ymax < 0) {  // the values near zero give way to zero itself
        std::vector<double> kept;
        for (double y : ys)
            if (std::fabs(y / (ymax - ymin)) > 0.5 / numticks) kept.push_back(y);
        kept.push_back(0.0);
        ys = kept;
    }
    std::vector<double> qs;
    for (double y : ys) {
        const double x = linearWidth * sinh(y / linearWidth);
        if (base > 1) {
            const double sign = x > 0 ? 1 : x < 0 ? -1 : 0;
            const double pow = sign * std::pow(base, std::floor(log(std::fabs(x)) / std::log(base)));
            if (subs.empty()) qs.push_back(pow);
            for (double s : subs) qs.push_back(pow * s);
        } else {
            const double pow = y == 0 ? 1 : std::pow(10.0, std::floor(support::log10(std::fabs(x))));
            qs.push_back(pow * std::nearbyint(x / pow));
        }
    }
    std::sort(qs.begin(), qs.end());
    qs.erase(std::unique(qs.begin(), qs.end()), qs.end());
    return qs.size() >= 2 ? qs : support::npLinspace(vmin, vmax, numticks);
}

void EngFormatter::setLocs(const std::vector<double>& locs) {
    locs_ = locs;
    if (locs_.empty()) return;
    const double vmin = std::min(vmin_, vmax_), vmax = std::max(vmin_, vmax_);
    computeOffset();
    if (settings_.useOffset && offset_ != 0) offset_ = support::npRound((vmin + vmax) / 2, 3);
    // the whole power of 1000 of the view's extent
    orderOfMagnitude_ = int(std::floor(std::log(vmax - vmin) / std::log(1000.0))) * 3;
    setFormat();
}

std::string EngFormatter::operator()(double x) const {
    if (locs_.empty() || offset_ == 0) return fixMinus(engineering(x));
    return ScalarFormatter::operator()(x);
}

std::string EngFormatter::offsetText() const {
    if (locs_.empty() || offset_ == 0) return "";
    std::string offset = engineering(offset_);
    if (offset_ > 0) offset = "+" + offset;
    std::string power = engineering(std::pow(10.0, orderOfMagnitude_));
    if (settings_.useMathText) {
        if (!power.empty()) power = "\\times" + power;
        return fixMinus("$" + power + offset + "$");
    }
    return fixMinus(power + offset);
}

std::string EngFormatter::engineering(double value) const {
    static const std::array<const char*, 21> prefixes = {"q", "r", "y", "z", "a", "f", "p", "n", "\xc2\xb5", "m", "",
                                                         "k", "M", "G", "T", "P", "E", "Z", "Y", "R", "Q"};
    const double sign = value < 0 ? -1 : 1;
    value = std::fabs(value);
    int pow10 = 0;
    if (value != 0) pow10 = int(std::clamp(std::floor(support::log10(value) / 3) * 3, -30.0, 30.0));
    double mant = sign * value / std::pow(10.0, pow10);
    const auto text = [&] { return places ? support::percentF(mant, *places) : support::percentG(mant, 6); };
    // The mantissa may round up to 1000: the next prefix then
    if (std::fabs(std::strtod(text().c_str(), nullptr)) >= 1000 && pow10 < 30) {
        mant /= 1000;
        pow10 += 3;
    }
    const std::string prefix = prefixes[std::size_t((pow10 + 30) / 3)];
    const std::string suffix = unit.empty() && prefix.empty() ? "" : sep + prefix + unit;
    return settings_.useMathText ? "$" + text() + "$" + suffix : text() + suffix;
}

std::string PercentFormatter::operator()(double x, double viewMin, double viewMax) const {
    const auto percent = [&](double v) { return 100.0 * (v / xmax); };
    int digits = 0;
    if (decimals) {
        digits = *decimals;
    } else if (const double range = percent(std::fabs(viewMax - viewMin)); range > 0) {
        // as many as tell apart twenty parts of the range, at most 5
        digits = int(std::clamp(std::ceil(2.0 - support::log10(2.0 * range)), 0.0, 5.0));
    }
    return support::percentF(percent(x), digits) + symbol;
}

}  // namespace calculate_plot::axes
