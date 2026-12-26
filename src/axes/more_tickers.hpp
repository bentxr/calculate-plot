// Derived from Matplotlib 3.11.2: lib/matplotlib/ticker.py (LinearLocator, MultipleLocator, IndexLocator,
// AsinhLocator, EngFormatter, PercentFormatter).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "axes/ticker.hpp"

#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::axes {

// ticker.LinearLocator(numticks): so many ticks from one end of the view to the other
struct LinearLocator {
    int numticks = 11;
    std::vector<double> tickValues(double vmin, double vmax) const;
    std::pair<double, double> viewLimits(double vmin, double vmax, bool roundNumbers) const;
};

// ticker.MultipleLocator(base, offset): the multiples of base, plus offset
struct MultipleLocator {
    double base = 1.0, offset = 0.0;  // (base > 0)
    std::vector<double> tickValues(double vmin, double vmax) const;
    std::pair<double, double> viewLimits(double dmin, double dmax, bool roundNumbers) const;
};

// ticker.IndexLocator(base, offset): every base-th from the start of the data interval, plus offset
struct IndexLocator {
    double base = 1.0, offset = 0.0;
    std::vector<double> tickValues(double dmin, double dmax) const;
};

// ticker.AsinhLocator(linear_width, numticks, symthresh, base, subs): evenly spaced on an asinh scale, then rounded to
// powers of base (to one digit for a base up to 1)
struct AsinhLocator {
    double linearWidth = 1.0;
    int numticks = 11;
    double symthresh = 0.2, base = 10;
    std::vector<double> subs;  // empty: None
    std::vector<double> operator()(double vmin, double vmax) const;  // __call__ for the view
    std::vector<double> tickValues(double vmin, double vmax) const;
};

// ticker.EngFormatter(unit, places, sep, useMathText, useOffset): engineering prefixes, multiples of 10**3
class EngFormatter : public ScalarFormatter {
public:
    std::string unit, sep = " ";
    std::optional<int> places;  // unset: '%g'
    void setLocs(const std::vector<double>& locs);
    std::string operator()(double x) const;
    std::string offsetText() const;

private:
    std::string engineering(double value) const;  // format_data
};

// ticker.PercentFormatter(xmax, decimals, symbol): x as a part of xmax, in percent
struct PercentFormatter {
    double xmax = 100;
    std::optional<int> decimals;  // unset: from the range on display
    std::string symbol = "%";
    std::string operator()(double x, double viewMin, double viewMax) const;  // (the minus still an ASCII one)
};

}  // namespace calculate_plot::axes
