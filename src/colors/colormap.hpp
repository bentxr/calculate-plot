// Derived from Matplotlib 3.11.2: lib/matplotlib/colors.py (Colormap, LinearSegmentedColormap with
// _create_lookup_table, ListedColormap), lib/matplotlib/cm.py (the registry with its reversed colormaps) and
// lib/matplotlib/colorizer.py (to_rgba of one-dimensional data).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colors.hpp"
#include "colors/norms.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::colors {

// A colormap: a lookup table of N colours, then the under, over and bad colours.
class Colormap {
public:
    // A registered colormap by name (data/colormaps.json, names ending in _r reversed); nullopt for other names.
    static std::optional<Colormap> named(const std::string& name);
    static std::vector<std::string> names();  // every registered name
    // ListedColormap(colors, name, under=, over=): a colormap of these colours (to_rgba_array of them), with
    // its own colours under and over the ends when given
    static Colormap listed(const std::vector<Rgba>& colors, const std::string& name, std::optional<Rgba> under = std::nullopt,
                           std::optional<Rgba> over = std::nullopt, std::optional<Rgba> bad = std::nullopt);
    using Segments = std::vector<std::array<double, 3>>;  // x, y0, y1
    // LinearSegmentedColormap(name, segmentdata, N, gamma): the segments of red, green, blue and alpha (empty: 1)
    static bool segmented(const std::string& name, const std::array<Segments, 4>& data, long long n, double gamma, Colormap* out, std::string* error);
    // LinearSegmentedColormap.from_list: the colours at these values, or evenly spaced without them
    static bool fromList(const std::string& name, const std::vector<Rgba>& colors, std::optional<std::vector<double>> values, long long n, double gamma,
                         Colormap* out, std::string* error);
    // _set_extremes: the colours given take the place of those it has
    void setExtremes(std::optional<Rgba> bad, std::optional<Rgba> under, std::optional<Rgba> over);
    Colormap withAlpha(double alpha) const;  // with_alpha: every colour of the table with it
    void rename(const std::string& name) { name_ = name; }

    const std::string& name() const { return name_; }
    std::size_t size() const { return std::size_t(n_); }  // N
    const std::vector<Rgba>& lut() const { return lut_; }  // N + 3 rows
    bool hasFunctionChannels() const;
    // monochrome: a listed colormap of identical colours (or of one); a segmented one never is
    bool monochrome() const;
    // resampled(lutsize); refused for a colormap whose channels matplotlib computes with functions
    bool resampled(long long lutsize, Colormap* out, std::string* error) const;
    Colormap reversed() const;

    // __call__(X, alpha, bytes): floats in [0, 1] (scaled by N), integers as indices; alpha None (nullptr), a
    // number (one value) or one per value. Bytes give integers 0-255 (as doubles).
    bool operator()(const MaskedArray& x, const std::vector<double>* alpha, bool bytes, std::vector<Rgba>* out,
                    std::string* error) const;

private:
    struct Channel {
        bool present = false;
        std::vector<std::array<double, 3>> segments;  // x, y0, y1
        std::vector<double> lut;                      // a function's values, at N = 256 only
    };
    void init();  // _init: the table from the colours or the segments
    void updateExtremes();  // _update_lut_extremes

    std::string name_;
    long long n_ = 0;
    bool listed_ = false;
    std::vector<Rgba> colors_;          // ListedColormap
    std::optional<Rgba> under_, over_;  // _rgba_under, _rgba_over
    Rgba bad_{0, 0, 0, 0};              // _rgba_bad
    double gamma_ = 1;                  // LinearSegmentedColormap: of red, green and blue
    std::array<Channel, 4> channels_;   // LinearSegmentedColormap: red, green, blue, alpha
    std::vector<Rgba> lut_;
};

// ScalarMappable.to_rgba of one-dimensional data: the norm, then the colormap (alpha None or a number).
bool mapColors(const MaskedArray& data, Norm& norm, const Colormap& cmap, std::optional<double> alpha,
               std::vector<Rgba>* out, std::string* error);

}  // namespace calculate_plot::colors
