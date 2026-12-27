// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/grid_helper_curvelinear.py and floating_axes.py.
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/axis_artist.hpp"
#include "engine/grid_finder.hpp"

namespace calculate_plot::engine {

// GridHelperCurveLinear: the grid of a transform, over what an Axes shows; with `range` that of floating_axes, whose grid
// has limits of its own
struct CurvedGrid {
    GridFinder finder;
    std::optional<std::array<double, 4>> range;  // x0, y0, x1, y1
    std::array<double, 4> extremes(Axes& axes) const;
    std::vector<GridFinder::Line> gridLines(Axes& axes, const std::string& axis) const;  // get_gridlines
    std::vector<std::string> labels(int nth, const GridLevels& levels) const;
};
using CurvedGridPtr = std::shared_ptr<const CurvedGrid>;

std::shared_ptr<AxisHelper> curvedFixedHelper(CurvedGridPtr grid, const std::string& side, std::optional<int> nthTicks);
std::shared_ptr<AxisHelper> curvedFloatingHelper(CurvedGridPtr grid, int nth, double value);

}  // namespace calculate_plot::engine
