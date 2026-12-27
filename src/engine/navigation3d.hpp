// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/axes3d.py (the mouse on an Axes3D; see navigation3d.cpp).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/axes.hpp"
#include "engine/axes3d.hpp"

#include <array>
#include <optional>
#include <string>

namespace calculate_plot::engine {

// A drag on 3D axes, event by event, in device pixels from the bottom-left. The axes stay where the press found them, also those
// that a layout engine would move at each drawing on the way. The axes are as they were once it is gone: what it
// leaves is in `angles` and `limits`.
class Navigation3D {
public:
    explicit Navigation3D(Axes& axes);
    ~Navigation3D();
    Navigation3D(const Navigation3D&) = delete;
    Navigation3D& operator=(const Navigation3D&) = delete;

    // Without a tool of the toolbar: a press, and each move with the button held: 1 turns the box, 2 moves it, 3 zooms
    void press(double x, double y);
    void move(int button, const std::string& key, double x, double y);
    // The toolbar's: drag_pan (false where matplotlib raises) and _set_view_from_bbox
    bool pan(double fromX, double fromY, double toX, double toY, const std::string& key);
    void zoomTo(double x0, double y0, double x1, double y1, bool in, const std::string& key);

    bool scale(double by);  // the limits, about their middle

    std::optional<std::array<double, 3>> angles() const { return turned_ ? std::optional(angles_) : std::nullopt; }  // elev, azim, roll
    const std::array<std::optional<std::array<double, 2>>, 3>& limits() const { return limits_; }                      // of x, y, z, as set
private:
    std::array<double, 6> scaledLimits() const;
    bool setLimits(const std::array<double, 6>& scaled);

    Axes& ax_;
    Axes3DState& three_;
    std::array<std::array<double, 2>, 3> before_{};
    std::array<double, 3> angles_{};
    std::array<double, 2> at_{};  // _sx, _sy
    bool turned_ = false;
    std::array<std::optional<std::array<double, 2>>, 3> limits_;
};

// Axes3D.format_coord at a point of the pane: the place on the nearest of the three planes behind the data
std::optional<std::string> pointerText3D(Axes& ax, double x, double y);

}  // namespace calculate_plot::engine
