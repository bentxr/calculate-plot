// Derived from Matplotlib 3.11.2: src/_path.h (point_in_path_impl, for one point and one closed polygon of straight lines).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <cmath>
#include <cstddef>
#include <vector>

namespace calculate_plot::tables {

// Whether (x, y) is inside the polygon whose corners are x, y, x, y ..., all finite; the last is joined to the first.
inline bool isInside(const std::vector<double>& corners, double x, double y) {
    if (!std::isfinite(x) || !std::isfinite(y)) return false;
    bool inside = false;
    double x0 = corners[corners.size() - 2], y0 = corners[corners.size() - 1];
    // the sides that a line from the point to the right crosses, counted as odd or even
    for (std::size_t i = 0; i + 1 < corners.size(); i += 2) {
        const double x1 = corners[i], y1 = corners[i + 1];
        const bool above = y1 >= y;
        if ((y0 >= y) != above && ((y1 - y) * (x0 - x1) >= (x1 - x) * (y0 - y1)) == above) inside = !inside;
        x0 = x1;
        y0 = y1;
    }
    return inside;
}

}  // namespace calculate_plot::tables
