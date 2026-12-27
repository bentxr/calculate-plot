// Derived from Matplotlib 3.11.2: lib/matplotlib/backend_bases.py, lib/matplotlib/axes/_base.py and
// lib/matplotlib/backends/backend_qt.py (see navigation.hpp).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/navigation.hpp"
#include "engine/navigation3d.hpp"
#include "support/histogram.hpp"
#include "support/log10.hpp"
#include "support/pyformat.hpp"
#include "support/pynum.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace calculate_plot::engine {

namespace {

using Points = std::array<double, 4>;  // x0, y0, x1, y1

// Bbox.transformed: the corners ll, ul and lr through the transform, the box of ll and (lr.x, ul.y)
Points transformedBox(const transforms::Transform& t, const Points& p) {
    const auto ll = t.transform(p[0], p[1]);
    const auto ul = t.transform(p[0], p[3]);
    const auto lr = t.transform(p[2], p[1]);
    return {ll[0], ll[1], lr[0], ul[1]};
}

// _get_pan_points' format_deltas
void formatDeltas(const std::string& key, double& dx, double& dy) {
    if (key == "control") {
        if (std::fabs(dx) > std::fabs(dy)) dy = dx;
        else dx = dy;
    } else if (key == "x") {
        dy = 0;
    } else if (key == "y") {
        dx = 0;
    } else if (key == "shift") {
        if (2 * std::fabs(dx) < std::fabs(dy)) dx = 0;
        else if (2 * std::fabs(dy) < std::fabs(dx)) dy = 0;
        else if (std::fabs(dx) > std::fabs(dy)) dy = dy / std::fabs(dy) * std::fabs(dx);
        else dx = dx / std::fabs(dx) * std::fabs(dy);
    }
}

// _start_event_axes_interaction: the Axes under the event that navigate (in_axes: the patch contains the point),
// by zorder from the top, each with its twins, down to the first that captures events (its patch is visible:
// forward_navigation_events 'auto')
std::vector<Axes*> axesToTrigger(Figure& figure, double x, double y, bool zoom) {
    std::vector<Axes*> axes;
    for (Axes* ax : figure.allAxes())  // (can_zoom: a polar Axes has no zoom box)
        if (ax->patch->containsPoint(x, y) && !(zoom && ax->polar)) axes.push_back(ax);
    std::map<double, std::vector<Axes*>, std::greater<double>> groups;
    for (auto it = axes.rbegin(); it != axes.rend(); ++it) groups[(*it)->zorder].push_back(*it);
    std::vector<Axes*> out;
    bool captured = false;
    for (auto& [zorder, members] : groups) {
        for (Axes* ax : members) {
            out.push_back(ax);
            if (ax->twinned) out.insert(out.end(), ax->twinned->begin(), ax->twinned->end());
            else out.push_back(ax);
            if (ax->patch->visible) {
                captured = true;
                break;
            }
        }
        if (captured) break;
    }
    std::vector<Axes*> unique;  // dict.fromkeys: the first of each, in order
    for (Axes* ax : out)
        if (std::find(unique.begin(), unique.end(), ax) == unique.end()) unique.push_back(ax);
    return unique;
}

bool joined(const Axes& a, const Axes& b, bool x) {
    const auto& members = a.shared(x).members;
    return std::find(members.begin(), members.end(), &b) != members.end();
}

// get_xbound / get_ybound: the view interval in increasing order
std::array<double, 2> bound(const Axis& axis) {
    const auto v = axis.viewInterval();
    return v[0] < v[1] ? v : std::array<double, 2>{v[1], v[0]};
}

// sorted([a, b]) (Python: b goes first only when b < a)
std::array<double, 2> sorted2(double a, double b) { return b < a ? std::array<double, 2>{b, a} : std::array<double, 2>{a, b}; }

// np.clip(v, lo, hi): NaN stays NaN
double clip(double v, double lo, double hi) {
    if (std::isnan(v)) return v;
    return std::min(std::max(v, lo), hi);
}

// The scale's transform of one direction applied to values of that direction (and its inverse)
double scaled(const Axis& axis, bool x, double v, bool inverse) {
    auto identity = std::make_shared<transforms::IdentityTransform>();
    auto t = x ? transforms::blend(axis.scaleTransform(), identity) : transforms::blend(identity, axis.scaleTransform());
    if (inverse) t = t->inverted();
    const auto p = x ? t->transform(v, 0.0) : t->transform(0.0, v);
    return x ? p[0] : p[1];
}

// What a gesture leaves 3D axes with
void add(std::vector<LimitChange>& out, Axes* ax, const Navigation3D& done) {
    static const char* const names[] = {"set_xlim", "set_ylim", "set_zlim"};
    if (const auto view = done.angles()) out.push_back({ax, true, std::nullopt, std::nullopt, "view_init", *view});
    for (std::size_t i = 0; i < 3; ++i)
        if (const auto& v = done.limits()[i]) out.push_back({ax, true, (*v)[0], (*v)[1], names[i], {}});
}

// The new limits of plane axes; those whose pixels are not finite are None (an underflow on a log scale, say)
void add(std::vector<LimitChange>& out, Axes* ax, const Points& result) {
    const Points back = transformedBox(*ax->transData, result);
    const auto value = [&](std::size_t i) { return std::isfinite(back[i]) ? std::optional<double>(result[i]) : std::nullopt; };
    out.push_back({ax, true, value(0), value(2), {}, {}});
    out.push_back({ax, false, value(1), value(3), {}, {}});
}

// Two fingers (Gesture::Tool::Pinch)
std::vector<LimitChange> pinch(const std::vector<Axes*>& axes, double ex, double ey, double tx, double ty, double factor) {
    std::vector<LimitChange> out;
    for (Axes* ax : axes) {
        if (ax->three) {
            Navigation3D drag(*ax);
            if (drag.pan(ex, ey, tx, ty, {})) drag.scale(1 / factor);
            add(out, ax, drag);
        } else if (ax->polar) {
            const auto v = ax->viewLim->points();
            out.push_back({ax, false, std::max(v[1], v[3]) / factor, std::nullopt, "set_rmax", {}});
        } else {
            const Points b = ax->bbox->points();
            add(out, ax, transformedBox(*ax->transData->inverted(), {ex + (b[0] - tx) / factor, ey + (b[1] - ty) / factor, ex + (b[2] - tx) / factor, ey + (b[3] - ty) / factor}));
        }
    }
    return out;
}

// `way`: the points of the drag after the press, in device pixels
std::vector<LimitChange> pan(const std::vector<Axes*>& axes, double ex, double ey, double tx, double ty,
                             const std::vector<std::array<double, 2>>& way, const NavigationGesture& g) {
    std::vector<LimitChange> out;
    for (Axes* ax : axes) {
        if (ax->three) {  // (either button)
            Navigation3D drag(*ax);
            std::array<double, 2> at{ex, ey};
            for (const auto& to : way) {
                drag.pan(at[0], at[1], std::trunc(to[0]), std::trunc(to[1]), g.key);
                at = {std::trunc(to[0]), std::trunc(to[1])};
            }
            add(out, ax, drag);
            continue;
        }
        if (ax->polar) {
            // PolarAxes.start_pan / drag_pan: the radial labels dragged round by the left button pressed within
            // pi / 45 of their angle; the outer radius scaled by the right button; nothing else
            const PolarAxesState& p = *ax->polar;
            const double angle = p.rlabelPosition() * (M_PI / 180.0);  // np.deg2rad(get_rlabel_position())
            const auto inverse = ax->transData->inverted();
            const auto start = inverse->transform(ex, ey);
            std::string mode;
            if (g.button == 1) {
                const double epsilon = M_PI / 45.0;
                if (angle - epsilon <= start[0] && start[0] <= angle + epsilon) mode = "drag_r_labels";
            } else if (g.button == 3) {
                mode = "zoom";
            }
            const auto now = inverse->transform(tx, ty);
            if (mode == "drag_r_labels") {
                const double dt = (start[0] - now[0]) * (180.0 / M_PI);  // np.rad2deg(startt - t)
                out.push_back({ax, true, p.rlabelPosition() - dt, std::nullopt, "set_rlabel_position", {}});
            } else if (mode == "zoom") {
                const auto v = ax->viewLim->points();
                const double scale = now[1] / start[1];
                out.push_back({ax, false, std::max(v[1], v[3]) / scale, std::nullopt, "set_rmax", {}});  // p.rmax / scale
            }
            continue;
        }
        // start_pan: the view, the transforms and the box as they are at the press
        const Points lim = ax->viewLim->points();
        const auto trans = ax->transData;
        const auto inverse = ax->transData->inverted();
        const Points bbox = ax->bbox->points();
        double dx = tx - ex, dy = ty - ey;
        if (dx == 0 && dy == 0) continue;
        Points result;
        if (g.button == 1) {
            formatDeltas(g.key, dx, dy);
            result = transformedBox(*inverse, {bbox[0] - dx, bbox[1] - dy, bbox[2] - dx, bbox[3] - dy});
        } else {
            dx = -dx / (bbox[2] - bbox[0]);
            dy = -dy / (bbox[3] - bbox[1]);
            formatDeltas(g.key, dx, dy);
            if (ax->aspect) dx = dy = 0.5 * (dx + dy);
            const double ax_ = std::pow(10.0, dx), ay = std::pow(10.0, dy);
            const Points old = transformedBox(*trans, lim);
            const Points moved = {ex + ax_ * (old[0] - ex), ey + ay * (old[1] - ey), ex + ax_ * (old[2] - ex), ey + ay * (old[3] - ey)};
            result = transformedBox(*inverse, moved);
        }
        add(out, ax, result);
    }
    return out;
}

std::vector<LimitChange> zoom(const std::vector<Axes*>& axes, double sx, double sy, double ex, double ey, const NavigationGesture& g) {
    std::vector<LimitChange> out;
    const bool in = g.button == 1;
    const std::string& mode = g.key;
    for (std::size_t i = 0; i < axes.size(); ++i) {
        Axes* ax = axes[i];
        if (ax->three) {
            Navigation3D drag(*ax);
            drag.zoomTo(sx, sy, ex, ey, in, mode);
            add(out, ax, drag);
            continue;
        }
        bool twinx = false, twiny = false;
        for (std::size_t k = 0; k < i; ++k) {
            twinx = twinx || joined(*ax, *axes[k], true);
            twiny = twiny || joined(*ax, *axes[k], false);
        }
        // _prepare_view_from_bbox((start_x, start_y, event.x, event.y), direction, key, twinx, twiny)
        const auto [xmin0, xmax0] = bound(*ax->xaxis);
        const auto [ymin0, ymax0] = bound(*ax->yaxis);
        const auto inverse = ax->transData->inverted();
        const auto start = inverse->transform(sx, sy);
        const auto stop = inverse->transform(ex, ey);
        auto xs = sorted2(start[0], stop[0]);
        auto ys = sorted2(start[1], stop[1]);
        double xmin = clip(xs[0], xmin0, xmax0), xmax = clip(xs[1], xmin0, xmax0);
        double ymin = clip(ys[0], ymin0, ymax0), ymax = clip(ys[1], ymin0, ymax0);
        if (twinx || mode == "y") xmin = xmin0, xmax = xmax0;
        if (twiny || mode == "x") ymin = ymin0, ymax = ymax0;
        std::array<double, 2> nx{xmin, xmax}, ny{ymin, ymax};
        if (!in) {
            const auto unzoom = [](const Axis& axis, bool x, double min0, double max0, double min, double max) {
                const double smin0 = scaled(axis, x, min0, false), smax0 = scaled(axis, x, max0, false);
                const double smin = scaled(axis, x, min, false), smax = scaled(axis, x, max, false);
                const double factor = (smax0 - smin0) / (smax - smin);
                const double smin1 = smin0 - factor * (smin - smin0);
                const double smax1 = smax0 + factor * (smax0 - smax);
                return std::array<double, 2>{scaled(axis, x, smin1, true), scaled(axis, x, smax1, true)};
            };
            nx = unzoom(*ax->xaxis, true, xmin0, xmax0, xmin, xmax);
            ny = unzoom(*ax->yaxis, false, ymin0, ymax0, ymin, ymax);
        }
        // set_xbound(lower, upper): set_xlim(sorted((lower, upper), reverse=xaxis_inverted()))
        const auto setBound = [&out, ax](bool x, std::array<double, 2> b) {
            const auto view = (x ? ax->xaxis : ax->yaxis)->viewInterval();
            auto s = sorted2(b[0], b[1]);
            if (view[1] < view[0]) std::swap(s[0], s[1]);
            out.push_back({ax, x, s[0], s[1], {}, {}});
        };
        if (!twinx && mode != "y") setBound(true, nx);
        if (!twiny && mode != "x") setBound(false, ny);
    }
    return out;
}

}  // namespace

std::array<double, 2> eventPosition(const Figure& figure, double ratio, double x, double y) {
    const auto p = figure.bbox->points();
    const double height = double(static_cast<long long>(std::max(p[1], p[3]) / ratio));
    return {x * ratio, (height - y) * ratio};
}

namespace {

// PolarAxes.format_coord(theta, r): theta in half turns and degrees and r, each to the precision a pixel gives (the
// largest change over the 3 x 3 pixels around); nothing where matplotlib raises
std::optional<std::string> polarCoord(Axes& ax, double theta, double r) {
    const auto screen = ax.transData->transform(theta, r);
    const auto inverse = ax.transData->inverted();
    std::vector<double> dts, drs;
    for (int dy = -1; dy <= 1; ++dy)  // np.stack(np.meshgrid([-1, 0, 1], [-1, 0, 1])).reshape((2, -1)).T
        for (int dx = -1; dx <= 1; ++dx) {
            const auto q = inverse->transform(screen[0] + dx, screen[1] + dy);
            dts.push_back(std::fabs(support::divmod(q[0] - theta + M_PI, 2 * M_PI).second - M_PI));
            drs.push_back(std::fabs(q[1] - r));
        }
    const double deltaT = support::npMax(dts), deltaR = support::npMax(drs);
    const double deltaHalfturns = deltaT / M_PI, deltaDegrees = deltaHalfturns * 180;
    if (theta < 0) theta += 2 * M_PI;
    const double halfturns = theta / M_PI, degrees = halfturns * 180;
    // format_sig: 'f' with the digits after the point that delta needs, max(0, -floor(log10(delta)))
    const auto fixed = [](double value, double delta) -> std::optional<std::string> {
        const double l = support::log10(delta);  // (math.log10 raises for delta <= 0; floor for NaN and inf)
        if (!(delta > 0) || !std::isfinite(l)) return std::nullopt;
        const double digits = -std::floor(l);
        return support::percentF(value, digits > 0 ? int(digits) : 0);
    };
    const auto t1 = fixed(halfturns, deltaHalfturns), t2 = fixed(degrees, deltaDegrees);
    const auto sig = gSigDigits(r, deltaR);
    if (!t1 || !t2 || !sig) return std::nullopt;
    const auto rText = support::percentFormat("%#." + std::to_string(*sig) + "g", r, false);
    if (rText.kind != support::Formatted::Text) return std::nullopt;
    return "\u03b8=" + *t1 + "\u03c0 (" + *t2 + "\u00b0), r=" + rText.text;
}

// FigureCanvasBase.inaxes: of the visible Axes whose patch holds the point, the topmost (the last of the highest zorder)
Axes* axesAt(Figure& figure, const std::array<double, 2>& e) {
    Axes* found = nullptr;
    for (Axes* ax : figure.allAxes())
        if (ax->visible && ax->patch->containsPoint(e[0], e[1]) && (!found || ax->zorder >= found->zorder)) found = ax;
    return found;
}

}  // namespace

std::string pointerText(Figure& figure, double ratio, double x, double y) {
    const auto e = eventPosition(figure, ratio, x, y);
    Axes* inaxes = axesAt(figure, e);
    if (!inaxes) return std::string();
    const auto data = inaxes->transData->inverted()->transform(e[0], e[1]);
    if (inaxes->polar || inaxes->three) {
        auto text = inaxes->polar ? polarCoord(*inaxes, data[0], data[1]) : pointerText3D(*inaxes, data[0], data[1]);
        if (!text) return std::string();
        text->erase(text->find_last_not_of(" \t\n\r\f\v") + 1);  // rstrip
        return *text;
    }
    // format_coord(xdata, ydata): of twins, each one's coordinates of the same pixel, by zorder
    std::vector<Axes*> twins = inaxes->twinned ? *inaxes->twinned : std::vector<Axes*>{inaxes};
    std::string s = "(x, y) = ";
    const auto pair = [](Axes& ax, double vx, double vy) -> std::optional<std::string> {
        const auto fx = ax.xaxis->formatDataShort(vx);
        const auto fy = ax.yaxis->formatDataShort(vy);
        if (!fx || !fy) return std::nullopt;
        return "(" + *fx + ", " + *fy + ")";
    };
    if (twins.size() == 1) {
        const auto p = pair(*inaxes, data[0], data[1]);
        if (!p) return std::string();
        s += *p;
    } else {
        const auto screen = inaxes->transData->transform(data[0], data[1]);
        std::stable_sort(twins.begin(), twins.end(), [](const Axes* a, const Axes* b) { return a->zorder < b->zorder; });
        for (std::size_t i = 0; i < twins.size(); ++i) {
            const auto d = twins[i]->transData->inverted()->transform(screen[0], screen[1]);
            const auto p = pair(*twins[i], d[0], d[1]);
            if (!p) return std::string();
            s += (i ? " | " : "") + *p;
        }
    }
    s.erase(s.find_last_not_of(" \t\n\r\f\v") + 1);  // rstrip
    return s;
}

std::vector<LimitChange> navigate(Figure& figure, double ratio, const NavigationGesture& g) {
    std::vector<std::array<double, 2>> way;
    for (const auto& p : g.between) way.push_back(eventPosition(figure, ratio, p[0], p[1]));
    way.push_back(eventPosition(figure, ratio, g.toX, g.toY));
    if (g.free) {
        const auto from = eventPosition(figure, ratio, g.fromX, g.fromY);
        Axes* ax = axesAt(figure, from);
        if (!ax || !ax->three) return {};
        Navigation3D drag(*ax);
        drag.press(from[0], from[1]);
        for (const auto& to : way)
            if (axesAt(figure, to) == ax) drag.move(g.button, g.key, to[0], to[1]);
        std::vector<LimitChange> out;
        add(out, ax, drag);
        return out;
    }
    if (g.button != 1 && g.button != 3 && !(g.pinch > 0)) return {};
    // FigureCanvasQT.mouseEventCoords: y from the bottom of get_width_height() (logical: int(bbox.max / ratio)),
    // then LocationEvent
    const auto p = figure.bbox->points();
    const double height = double(static_cast<long long>(std::max(p[1], p[3]) / ratio));
    // LocationEvent keeps int(x) and int(y): whole device pixels, truncated
    const auto whole = [](double v) { return std::trunc(v); };
    const double ex = whole(g.fromX * ratio), ey = whole((height - g.fromY) * ratio);
    const double tx = whole(g.toX * ratio), ty = whole((height - g.toY) * ratio);
    const std::vector<Axes*> axes = axesToTrigger(figure, ex, ey, g.zoom);
    if (axes.empty()) return {};
    if (g.pinch > 0) return ex == tx && ey == ty && g.pinch == 1 ? std::vector<LimitChange>() : pinch(axes, ex, ey, tx, ty, g.pinch);
    if (!g.zoom) return pan(axes, ex, ey, tx, ty, way, g);
    // release_zoom: a drag of less than 5 pixels (in a direction that counts) cancels
    if ((std::fabs(tx - ex) < 5 && g.key != "y") || (std::fabs(ty - ey) < 5 && g.key != "x")) return {};
    return zoom(axes, ex, ey, tx, ty, g);
}

}  // namespace calculate_plot::engine
