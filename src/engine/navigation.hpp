// Derived from Matplotlib 3.11.2: lib/matplotlib/backend_bases.py (NavigationToolbar2: press_pan, drag_pan,
// press_zoom, release_zoom, _start_event_axes_interaction, _mouse_event_to_message, LocationEvent,
// FigureCanvasBase.inaxes), lib/matplotlib/axes/_base.py (format_coord, start_pan,
// _get_pan_points, drag_pan, _prepare_view_from_bbox, _set_view_from_bbox, set_xbound / set_ybound) and
// lib/matplotlib/backends/backend_qt.py (FigureCanvasQT.mouseEventCoords).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/axes.hpp"
#include "engine/figure.hpp"

#include <array>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

// A toolbar gesture in logical pixels from the canvas' top-left (Qt's widget coordinates).
struct NavigationGesture {
    bool zoom = false;  // the zoom-to-rectangle tool; else pan
    bool free = false;  // no tool: what the mouse does on 3D axes alone
    int button = 1;     // MouseButton: 1 left, 2 middle, 3 right
    std::string key;    // event.key
    double fromX = 0, fromY = 0, toX = 0, toY = 0;
    std::vector<std::array<double, 2>> between;  // where the pointer was told to be on its way (3D axes only)
    double pinch = 0;   // two fingers, and how much farther apart they are; 0: a pointer
};

// What the toolbar sets on one Axes: set_xlim / set_ylim with these bounds (nullopt: None, the old bound stays);
// on a polar Axes `method` set_rlabel_position or set_rmax with `lo`; on 3D axes set_zlim too, or view_init with `view`.
struct LimitChange {
    Axes* axes = nullptr;
    bool x = true;
    std::optional<double> lo, hi;
    std::string method;
    std::array<double, 3> view{};  // elev, azim, roll
};

// The limits the gesture sets, in the order the toolbar sets them, on a figure drawn on a canvas at `ratio`
// device pixels per logical pixel (its layout and aspects applied). Nothing: the toolbar does nothing.
std::vector<LimitChange> navigate(Figure& figure, double ratio, const NavigationGesture& gesture);

// NavigationToolbar2._mouse_event_to_message for the pointer at (x, y), logical pixels from the top-left, on the
// same drawn figure: the format_coord of the topmost Axes under it ("" outside every Axes, or where matplotlib
// raises while formatting).
std::string pointerText(Figure& figure, double ratio, double x, double y);

// A pointer's position, logical pixels from the top-left, in device pixels from the bottom-left as mouseEventCoords gives it
// (LocationEvent finds inaxes and xdata, ydata from it before it keeps int() of it as x, y)
std::array<double, 2> eventPosition(const Figure& figure, double ratio, double x, double y);

}  // namespace calculate_plot::engine
