// Derived from Matplotlib 3.11.2: lib/matplotlib/colors.py (MultivarColormap, BivarColormap, SegmentedBivarColormap,
// BivarColormapFromImage) and lib/matplotlib/_cm_multivar.py, _cm_bivar.py (the registered ones).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colormap.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::colors {

// A colormap of several variables, one colormap each, their colours added (or subtracted from white).
class MultivarColormap {
public:
    std::vector<Colormap> parts;
    bool subtract = false;  // 'sRGB_sub'
    Rgba bad{0, 0, 0, 0};

    static std::optional<MultivarColormap> named(const std::string& name);
    // One array per variable, all of one shape
    bool operator()(const std::vector<MaskedArray>& x, std::optional<double> alpha, bool bytes, bool clip, std::vector<Rgba>* out, std::string* error) const;
};

// A colormap of two variables: a table of n rows (the first) by m columns.
class BivarColormap {
public:
    std::string name;
    long long n = 0, m = 0;
    std::string shape = "square";  // or 'circle', 'ignore', 'circleignore'
    std::array<double, 2> origin{0, 0};
    Rgba bad{0, 0, 0, 0}, outside{1, 0, 1, 1};
    std::vector<Rgba> lut;  // by rows
    bool single = false;    // the table is of float32, and so are its colours

    static std::optional<BivarColormap> named(const std::string& name);
    // SegmentedBivarColormap: a patch of rows by cols RGB colours, interpolated to a table of size by size
    static BivarColormap segmented(const std::vector<std::array<double, 3>>& patch, long long rows, long long cols, long long size);

    bool operator()(const MaskedArray& x0, const MaskedArray& x1, std::optional<double> alpha, bool bytes, std::vector<Rgba>* out, std::string* error) const;
    // resampled: the size along each variable (0: its own); negative reverses it
    bool resampled(std::array<long long, 2> size, bool transposed, BivarColormap* out, std::string* error) const;
    Colormap slice(int variable) const;  // [0] and [1]: along a variable, the other at the origin
};

}  // namespace calculate_plot::colors
