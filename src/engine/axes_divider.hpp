// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axes_grid1/axes_size.py (Fixed, Scaled, AxesX, AxesY, MaxWidth, MaxHeight,
// Fraction, Add, from_any, _AxesDecorationsSize) and axes_divider.py (Divider, SubplotDivider, AxesDivider, HBoxDivider, VBoxDivider).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Figure;
class Renderer;

// axes_size: a size has a part that grows with the space there is and another in inches
struct DividerSize {
    using Pair = std::array<double, 2>;  // relative, absolute
    std::function<Pair(Renderer*)> get;
};
using SizePtr = std::shared_ptr<const DividerSize>;

SizePtr fixedSize(double inches);
SizePtr scaledSize(double part);
SizePtr sumOf(SizePtr a, SizePtr b);
// The data width (or height) of the Axes, `aspect` times; no aspect: "axes", that of `reference` over its own (AxesX), or its own (AxesY)
SizePtr axesSize(Axes& axes, bool x, std::optional<double> aspect, Axes* reference);
SizePtr fractionOf(double fraction, SizePtr reference);  // no reference: a relative part

// Divider and what derives from it: a rectangle cut in columns and rows
class AxesDivider {
public:
    enum class Kind { Cells, HBox, VBox };
    Kind kind() const { return kind_; }
    AxesDivider(Figure& figure, Kind kind) : figure_(figure), kind_(kind) {}

    std::vector<SizePtr> horizontal, vertical;
    std::function<std::array<double, 4>()> position;  // of the rectangle: x, y, w, h in the figure
    std::function<bool()> keepsAspect;                // get_aspect
    std::array<double, 2> anchor{0.5, 0.5};

    enum class Side { Left, Right, Bottom, Top };
    void appendSize(Side side, SizePtr size);
    // new_locator: a cell, or the cells up to another that is not in it; it stays the same cell when sizes are put before it
    struct Cell {
        int x, y, x1, y1;
    };
    Cell cell(int x, int y, std::optional<int> x1 = {}, std::optional<int> y1 = {}) const;
    std::array<double, 4> locate(const Cell& at, Renderer* renderer) const;  // the corners x0, y0, x1, y1

    int xReference() const { return xref_; }
    int yReference() const { return yref_; }

private:
    Figure& figure_;
    Kind kind_;
    int xref_ = 0, yref_ = 0;
};

}  // namespace calculate_plot::engine
