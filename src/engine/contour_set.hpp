// Derived from Matplotlib 3.11.2: lib/matplotlib/contour.py (ContourSet, QuadContourSet) and
// lib/matplotlib/cbook.py (_resize_sequence).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/collections.hpp"
#include "engine/image.hpp"
#include "tri/triangulation.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

// What QuadContourSet takes from Axes.contour and Axes.contourf: the grid (x and y given, 1-D as one row or
// 2-D, or made from z's shape), z, and the keywords that shape the set.
struct ContourArgs {
    bool filled = false;
    std::optional<std::vector<std::vector<double>>> x, y;
    int xDims = 0, yDims = 0;  // 1: x (or y) given in one dimension, as one row
    transforms::TransformPtr toData;  // from the grid's coordinates to the data's, for a grid in others (null: in the data's)
    ImageArray z;
    std::optional<std::vector<double>> levels;  // levels as a sequence
    std::optional<long long> nlevels;           // levels as an integer: how many a locator picks (None: 7)
    std::optional<std::vector<double>> linewidths;          // one is repeated, several cycled
    std::optional<std::vector<Collection::Dashes>> linestyles;  // likewise
    std::optional<Collection::Dashes> negativeLinestyles;          // None: rcParams["contour.negative_linestyle"]
    std::optional<double> alpha;
    std::optional<std::string> origin;  // None, 'lower', 'upper' or 'image'
    std::optional<std::array<double, 4>> extent;
    colors::Colormap cmap;  // the colormap (rcParams["image.cmap"] for None)
    bool cmapGiven = false;
    std::optional<std::vector<colors::Rgba>> colors;  // colors=: one colour or several
    std::shared_ptr<colors::Norm> norm;                // the norm (a Normalize for None)
    bool logNorm = false;                              // the norm is a LogNorm, or the locator a LogLocator
    std::function<std::vector<double>(double, double)> tickValues;  // locator=: its tick_values
    bool allTicks = false;                             // the locator is symmetric: its ticks are not trimmed
    std::optional<double> vmin, vmax;
    std::string extend = "neither";
    std::vector<std::optional<std::string>> hatches{std::nullopt};  // cycled over the filled regions
    std::optional<bool> antialiased, cornerMask;
    long long nchunk = 0;
    std::optional<std::string> algorithm;  // None: rcParams["contour.algorithm"]
    // a TriContourSet's (tricontour, tricontourf): the triangulation and z at its points (x, y and z above unused)
    std::shared_ptr<tri::Triangulation> triangulation;
    std::vector<double> triZ;
    colors::DType triZDtype = colors::DType::Float64;
    // contour(another set): the arguments above hold that set's grid, and these the extent it had
    std::optional<std::array<std::array<double, 2>, 2>> gridExtent;
    bool keepGrid = false;  // the set may be given to another call: it keeps its grid
};

class Text;

// A QuadContourSet: one path of lines (or of filled regions) per level, drawn as a collection.
class ContourSet : public Collection {
public:
    // QuadContourSet(ax, *args, **kwargs) up to adding it to the Axes: the levels, the colours and the paths.
    // False and matplotlib's message when it raises, or a "not supported yet" message.
    static std::unique_ptr<ContourSet> make(const rc::Params& rc, const ContourArgs& args, std::string* error);
    // ContourSet.draw: filled regions with hatches are drawn one at a time, each with its own hatch
    void draw(Renderer& renderer) override;

    bool filled = false;
    bool logscale = false;
    std::string extend = "neither";
    std::vector<std::optional<std::string>> hatches{std::nullopt};
    std::vector<double> levels;          // levels
    std::vector<double> extendedLevels;  // _levels: with the extensions' -1e250 and 1e250 (1e-250 on a log scale)
    std::vector<double> layers;          // the levels, or the middle of each pair of them for filled contours
    double zmin = 0, zmax = 0;
    std::array<double, 2> mins{}, maxs{};  // _mins, _maxs: the grid's extent
    // clabel's labels (labelTexts) with the values their colours map (labelCValues)
    struct Label {
        Text* text;
        double value;
    };
    std::vector<Label> labels;
    std::shared_ptr<const ContourArgs> grid;  // x, y and z as the generator took them, when they are kept
    int clabels = 0;                 // how many clabel calls there were
    bool labelColorsGiven = false;   // one of them had colors=
    // ContourSet.changed: the regions or lines and the labels take the colours of the colormap and the limits as they
    // are now
    bool changed(std::string* error);

private:
    explicit ContourSet(const rc::Params& rc);
};

}  // namespace calculate_plot::engine
