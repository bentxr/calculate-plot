// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/axes3d.py (Axes3D._on_move, _arcball, drag_pan,
// _set_view_from_bbox, _zoom_data_limits, _scale_axis_limits, _set_lims_from_transformed, format_coord, _calc_coord; _Quaternion).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/navigation3d.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::engine {

namespace {

using proj3d::Vec3;

constexpr double kRadians = M_PI / 180.0, kDegrees = 180.0 / M_PI;

double dot(const Vec3& a, const Vec3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double norm(const Vec3& v) { return std::sqrt(dot(v, v)); }
Vec3 cross(const Vec3& a, const Vec3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
Vec3 minus(const Vec3& v) { return {-v[0], -v[1], -v[2]}; }

struct Quaternion {
    double scalar = 1;
    Vec3 vector{};
    Quaternion operator*(const Quaternion& o) const {
        const Vec3 c = cross(vector, o.vector);
        Quaternion out{scalar * o.scalar - dot(vector, o.vector), {}};
        for (std::size_t i = 0; i < 3; ++i) out.vector[i] = scalar * o.vector[i] + vector[i] * o.scalar + c[i];
        return out;
    }
};

// The turn of `angle` twice about `axis`, whose length is `length`
Quaternion turn(const Vec3& axis, double length, double angle) {
    const double s = std::sin(angle);
    return {std::cos(angle), {axis[0] * s / length, axis[1] * s / length, axis[2] * s / length}};
}

Quaternion rotateFromTo(const Vec3& a, const Vec3& b) {
    Vec3 k = cross(a, b);
    const double length = norm(k);
    if (length != 0) return turn(k, length, std::atan2(length, dot(a, b)) / 2);
    if (!(dot(a, b) < 0)) return {};
    std::size_t least = 0;
    for (std::size_t i = 1; i < 3; ++i)
        if (a[i] * a[i] < a[least] * a[least]) least = i;
    Vec3 any{};
    any[least] = 1;
    k = cross(a, any);
    const double n = norm(k);
    return {0, {k[0] / n, k[1] / n, k[2] / n}};
}

Quaternion fromCardan(double elev, double azim, double roll) {
    const double ca = std::cos(azim / 2), sa = std::sin(azim / 2), ce = std::cos(elev / 2), se = std::sin(elev / 2), cr = std::cos(roll / 2), sr = std::sin(roll / 2);
    return {ca * ce * cr + sa * se * sr, {ca * ce * sr - sa * se * cr, ca * se * cr + sa * ce * sr, ca * se * sr - sa * ce * cr}};
}

std::array<double, 3> cardanAngles(const Quaternion& q) {
    const double w = q.scalar, x = q.vector[0], y = q.vector[1], z = q.vector[2];
    const double azim = std::atan2(2 * (-w * z + x * y), w * w + x * x - y * y - z * z);
    const double sine = 2 * (w * y + z * x) / (w * w + x * x + y * y + z * z);
    const double elev = std::asin(std::isnan(sine) ? sine : std::min(std::max(sine, -1.0), 1.0));
    const double roll = std::atan2(2 * (w * x - y * z), w * w - x * x - y * y + z * z);
    return {elev, azim, roll};
}

// Axes3D._arcball: a point of the pane on Holroyd's ball, with a border where the sphere goes over into a hyperbola
Vec3 arcball(double x, double y, const rc::Params& rc) {
    const double s = rc.number("axes3d.trackballsize") / 2, b = rc.number("axes3d.trackballborder") / s;
    x /= s, y /= s;
    const double r2 = x * x + y * y, r = std::sqrt(r2), ra = 1 + b, a = b * (1 + b / 2), ri = 2 / (ra + 1 / ra);
    if (r < ri) return {std::sqrt(1 - r2), x, y};
    if (r < ra) {
        const double dr = ra - r;
        const Vec3 p{a - std::sqrt((a + dr) * (a - dr)), x, y};
        const double n = norm(p);
        return {p[0] / n, p[1] / n, p[2] / n};
    }
    return {0, x / r, y / r};
}

}  // namespace

Navigation3D::Navigation3D(Axes& axes) : ax_(axes), three_(*axes.three) {
    for (std::size_t i = 0; i < 3; ++i) before_[i] = three_.axis(i).viewInterval();
    angles_ = {three_.view.elev, three_.view.azim, three_.view.roll};
}

Navigation3D::~Navigation3D() {
    for (std::size_t i = 0; i < 3; ++i) three_.axis(i).setViewInterval(before_[i][0], before_[i][1]);
}

std::array<double, 6> Navigation3D::scaledLimits() const {
    std::array<double, 6> out{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto v = three_.axis(i).viewInterval();
        out[2 * i] = three_.axis(i).scaleForward(v[0]), out[2 * i + 1] = three_.axis(i).scaleForward(v[1]);
    }
    return out;
}

bool Navigation3D::setLimits(const std::array<double, 6>& scaled) {
    std::array<std::array<double, 2>, 3> to{};
    for (std::size_t i = 0; i < 3; ++i) {
        const Axis& a = three_.axis(i);
        double low = a.scaleInverse(scaled[2 * i]), high = a.scaleInverse(scaled[2 * i + 1]);
        // limit_range_for_scale
        const double least = std::isfinite(a.minpos()) ? a.minpos() : a.scale() == "logit" ? 1e-7 : 1e-300;
        if (a.logScale() || a.scale() == "logit") low = low <= 0 ? least : low;
        if (a.logScale()) high = high <= 0 ? least : high;
        if (a.scale() == "logit") high = high >= 1 ? 1 - least : high;
        to[i] = {low, high};
    }
    for (std::size_t i = 0; i < 3; ++i) {
        auto [low, high] = to[i];
        if (!std::isfinite(low) || !std::isfinite(high)) return false;  // (raises)
        const Axes& holder = three_.holder(i);
        if (holder.limitMargin() > 0) std::tie(low, high) = holder.widenedLimits(three_.axis(i), low, high, holder.limitMargin());
        if (!std::isfinite(low) || !std::isfinite(high)) return false;
        three_.axis(i).setLim(low, high, std::nullopt, false);
        limits_[i] = to[i];
    }
    return true;
}

bool Navigation3D::pan(double fromX, double fromY, double toX, double toY, const std::string& key) {
    const auto inverse = ax_.transData->inverted();
    const auto to = inverse->transform(toX, toY), from = inverse->transform(fromX, fromY);
    const double du = key == "y" ? 0 : to[0] - from[0], dv = key == "x" ? 0 : to[1] - from[1];
    if (du == 0 && dv == 0) return true;
    const proj3d::ViewAxes& r = three_.projection.axes;
    const std::array<double, 6> v = scaledLimits();
    std::array<double, 6> moved{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto part = [&](double along) { return -along / three_.view.boxAspect[i] * three_.view.distance; };
        const double by = (v[2 * i + 1] - v[2 * i]) * (part(r.u[i]) * du + part(r.v[i]) * dv + part(r.w[i]) * 0);
        moved[2 * i] = v[2 * i] + by, moved[2 * i + 1] = v[2 * i + 1] + by;
    }
    return setLimits(moved);
}

bool Navigation3D::scale(double by) {
    const std::array<double, 6> v = scaledLimits();
    std::array<double, 6> out{};
    for (std::size_t i = 0; i < 3; ++i) {
        const double centre = (v[2 * i + 1] + v[2 * i]) / 2, range = v[2 * i + 1] - v[2 * i];
        out[2 * i] = centre - range * by / 2, out[2 * i + 1] = centre + range * by / 2;
    }
    return setLimits(out);
}

void Navigation3D::zoomTo(double x0, double y0, double x1, double y1, bool in, const std::string& key) {
    const auto b = ax_.bbox->points();
    const double left = std::min(b[0], b[2]), right = std::max(b[0], b[2]), bottom = std::min(b[1], b[3]), top = std::max(b[1], b[3]);
    if (key == "x") y0 = bottom, y1 = top;
    else if (key == "y") x0 = left, x1 = right;
    if (x1 < x0) std::swap(x0, x1);
    if (y1 < y0) std::swap(y0, y1);
    x0 = std::min(std::max(x0, left), right), x1 = std::min(std::max(x1, left), right);
    y0 = std::min(std::max(y0, bottom), top), y1 = std::min(std::max(y1, bottom), top);
    if (!pan((x0 + x1) / 2, (y0 + y1) / 2, (right + left) / 2, (top + bottom) / 2, {})) return;
    const double u = std::fabs(x0 - x1) / (right - left), v = std::fabs(y0 - y1) / (top - bottom), by = std::max(u, v);
    scale(in ? by : 1 / by);
}

void Navigation3D::press(double x, double y) { at_ = ax_.transData->inverted()->transform(x, y); }

void Navigation3D::move(int button, const std::string& key, double x, double y) {
    const auto to = ax_.transData->inverted()->transform(x, y);
    const double dx = to[0] - at_[0], dy = to[1] - at_[1];
    const auto pane = ax_.transLimits->inverted();
    const auto low = pane->transform(0, 0), high = pane->transform(1, 1);
    const double w = high[0] - low[0], h = high[1] - low[1];
    if (button == 1) {
        if (dx == 0 && dy == 0) return;
        const rc::Params& rc = ax_.patch->rc();
        const std::string style = rc.text("axes3d.mouserotationstyle");
        auto [elev, azim, roll] = angles_;
        if (style == "azel") {
            const double r = roll * kRadians;
            const double up = -(dy / h) * 180 * std::cos(r) + dx / w * 180 * std::sin(r);
            const double around = -(dy / h) * 180 * std::sin(r) - dx / w * 180 * std::cos(r);
            elev += up, azim += around;
        } else {
            const Quaternion q = fromCardan(elev * kRadians, azim * kRadians, roll * kRadians);
            Quaternion by;
            if (style == "trackball") {
                const Vec3 k{0, -dy / h, dx / w};
                const double length = norm(k);
                by = turn(k, length, length / rc.number("axes3d.trackballsize"));
            } else {
                const Vec3 from = arcball(at_[0] / w, at_[1] / h, rc), now = arcball(to[0] / w, to[1] / h, rc);
                by = style == "sphere" ? rotateFromTo(from, now) : Quaternion{0, now} * Quaternion{0, minus(from)};
            }
            const auto angles = cardanAngles(by * q);
            elev = angles[0] * kDegrees, azim = angles[1] * kDegrees, roll = angles[2] * kDegrees;
        }
        const double step = rc.number("axes3d.snap_rotation");
        if (step > 0 && key == "control")
            for (double* a : {&elev, &azim, &roll}) *a = step * (std::nearbyint(*a / step) + 0.0);
        angles_ = {elev, azim, roll};
        turned_ = true;
    } else if (button == 2) {
        const auto from = ax_.transData->transform(at_[0], at_[1]);
        if (!pan(from[0], from[1], std::trunc(x), std::trunc(y), {})) return;
    } else if (button == 3) {
        if (!scale(h / (h - dy))) return;
    }
    at_ = to;
}

std::optional<std::string> pointerText3D(Axes& ax, double xv, double yv) {
    Axes3DState& three = *ax.three;
    const proj3d::View& view = three.view;
    const bool flat = std::isinf(view.focalLength);
    // the point of the pane in the scales' coordinates, and from there to the camera
    const proj3d::Matrix4 m = proj3d::inverse(three.projection.matrix);
    const std::array<double, 4> from{xv, yv, flat ? 1.0 : -1 / view.focalLength, 1};
    std::array<double, 4> p{};
    for (std::size_t i = 0; i < 4; ++i) p[i] = (m[i][0] * from[0] + m[i][2] * from[2]) + (m[i][1] * from[1] + m[i][3] * from[3]);
    if (p[3] != 0)
        for (std::size_t i = 0; i < 3; ++i) p[i] /= p[3];
    const std::array<double, 3> panes = three.paneLocations();
    Vec3 toCamera{};
    std::size_t pane = 0;
    double by = 0;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto v = three.axis(i).viewInterval();
        const double low = three.axis(i).scaleForward(v[0]), high = three.axis(i).scaleForward(v[1]);
        const double eye = (high + low) / 2 + three.projection.axes.w[i] * view.distance * (high - low) / view.boxAspect[i] * (flat ? 1e9 : view.focalLength);
        toCamera[i] = eye - p[i];
        const double scale = toCamera[i] == 0 ? HUGE_VAL : (panes[i] - p[i]) / toCamera[i];
        if (i == 0 || std::fabs(scale) < std::fabs(by) || (std::isnan(scale) && !std::isnan(by))) by = scale, pane = i;  // (np.argmin)
    }
    std::string out;
    for (std::size_t i = 0; i < 3; ++i) {
        const auto text = three.axis(i).formatDataShort(three.axis(i).scaleInverse(p[i] + by * toCamera[i]), &ax);
        if (!text) return std::nullopt;
        out += std::string(i ? ", " : "") + "xyz"[i] + (i == pane ? " pane=" : "=") + *text;
    }
    return out;
}

}  // namespace calculate_plot::engine
