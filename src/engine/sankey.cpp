// Derived from Matplotlib 3.11.2: lib/matplotlib/sankey.py (Sankey).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/sankey.hpp"

#include "engine/path.hpp"
#include "support/pyformat.hpp"
#include "transforms/transforms.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::engine {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr double kRight = 0, kUp = 1, kDown = 3;  // (angles in quarter turns)

std::string text(long long n) { return std::to_string(n); }

}  // namespace

Sankey::Sankey(const Settings& settings)
    : set_(settings), pitch_(std::tan(kPi * (1 - settings.headAngle / 180.0) / 2.0)),
      extent_{std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(),
              -std::numeric_limits<double>::infinity()} {}

bool Sankey::make(const Settings& s, std::optional<Sankey>* out, std::string* error) {
    if (s.gap < 0) return *error = "'gap' is negative, which is not allowed because it would cause the paths to overlap", false;
    if (s.radius > s.gap) return *error = "'radius' is greater than 'gap', which is not allowed because it would cause the paths to overlap", false;
    if (s.headAngle < 0)
        return *error = "'head_angle' is negative, which is not allowed because it would cause inputs to look like outputs and vice versa", false;
    if (s.tolerance < 0) return *error = "'tolerance' is negative, but it must be a magnitude", false;
    *out = Sankey(s);
    return true;
}

// _arc: a quarter of a circle
void Sankey::arc(Outlined& path, int quadrant, bool cw, double radius, Point center) {
    static const double arcVertices[7][2] = {{1.00000000e+00, 0.00000000e+00}, {1.00000000e+00, 2.65114773e-01}, {8.94571235e-01, 5.19642327e-01},
                                             {7.07106781e-01, 7.07106781e-01}, {5.19642327e-01, 8.94571235e-01}, {2.65114773e-01, 1.00000000e+00},
                                             {0.00000000e+00, 1.00000000e+00}};
    if (quadrant > 1) radius = -radius;  // rotate 180 deg
    for (int i = 0; i < 7; ++i) {
        const double x = arcVertices[i][0], y = arcVertices[i][1];
        const Point v = quadrant == 0 || quadrant == 2 ? (cw ? Point{x, y} : Point{y, x}) : (cw ? Point{-y, x} : Point{-x, y});
        path.push_back({static_cast<unsigned char>(i ? CURVE4 : LINETO), {radius * v[0] + center[0], radius * v[1] + center[1]}});
    }
}

std::pair<Sankey::Point, Sankey::Point> Sankey::addInput(Outlined& path, double angle, double flow, double length) const {
    auto [x, y] = path.back().at;  // the last point as a reference
    const double dipdepth = (flow / 2) * pitch_;
    const auto line = [&](double px, double py) { path.push_back({LINETO, {px, py}}); };
    if (angle == kRight) {
        x -= length;
        const Point dip = {x + dipdepth, y + flow / 2.0};
        line(x, y), line(dip[0], dip[1]), line(x, y + flow), line(x + set_.gap, y + flow);
        return {dip, {dip[0] - set_.offset, dip[1]}};
    }
    x -= set_.gap;
    const double sign = angle == kUp ? 1 : -1;
    const Point dip = {x - flow / 2, y - sign * (length - dipdepth)};
    const int quadrant = angle == kDown ? 2 : 1;
    // the inner arc isn't needed if the inner radius is zero
    if (set_.radius != 0) arc(path, quadrant, angle == kUp, set_.radius, {x + set_.radius, y - sign * set_.radius});
    else line(x, y);
    line(x, y - sign * length), line(dip[0], dip[1]), line(x - flow, y - sign * length);
    arc(path, quadrant, angle == kDown, flow + set_.radius, {x + set_.radius, y - sign * set_.radius});
    line(x - flow, y + sign * flow);
    return {dip, {dip[0], dip[1] - sign * set_.offset}};
}

std::pair<Sankey::Point, Sankey::Point> Sankey::addOutput(Outlined& path, double angle, double flow, double length) const {
    auto [x, y] = path.back().at;
    const double tipheight = (set_.shoulder - flow / 2) * pitch_, shoulder = set_.shoulder;
    const auto line = [&](double px, double py) { path.push_back({LINETO, {px, py}}); };
    if (angle == kRight) {
        x += length;
        const Point tip = {x + tipheight, y + flow / 2.0};
        line(x, y), line(x, y + shoulder), line(tip[0], tip[1]), line(x, y - shoulder + flow), line(x, y + flow), line(x - set_.gap, y + flow);
        return {tip, {tip[0] + set_.offset, tip[1]}};
    }
    x += set_.gap;
    const double sign = angle == kUp ? 1 : -1;
    const int quadrant = angle == kUp ? 3 : 0;
    const Point tip = {x - flow / 2.0, y + sign * (length + tipheight)};
    if (set_.radius != 0) arc(path, quadrant, angle == kUp, set_.radius, {x - set_.radius, y + sign * set_.radius});
    else line(x, y);
    line(x, y + sign * length), line(x - shoulder, y + sign * length), line(tip[0], tip[1]);
    line(x + shoulder - flow, y + sign * length), line(x - flow, y + sign * length);
    arc(path, quadrant, angle == kDown, set_.radius - flow, {x - set_.radius, y + sign * set_.radius});
    line(x - flow, y + sign * flow);
    return {tip, {tip[0], tip[1] + sign * set_.offset}};
}

bool Sankey::add(const System& s, Outline* out, std::string* error) {
    const std::vector<double>& flows = s.flows;
    const std::size_t n = flows.size();
    double rotation = s.rotation / 90.0;
    if (s.trunklength < 0) return *error = "'trunklength' is negative, which is not allowed because it would cause poor layout", false;
    std::vector<double> scaled;
    double gain = 0, loss = 0;
    for (double flow : flows) scaled.push_back(set_.scale * flow);
    for (double flow : scaled) gain += flow > 0 ? flow : 0, loss += flow < 0 ? flow : 0;
    const Diagram* prior = nullptr;
    const std::size_t from = std::size_t(std::max(0ll, s.connect[0])), to = std::size_t(std::max(0ll, s.connect[1]));
    if (s.prior) {
        if (*s.prior < 0) return *error = "The index of the prior diagram is negative", false;
        if (std::min(s.connect[0], s.connect[1]) < 0) return *error = "At least one of the connection indices is negative", false;
        if (std::size_t(*s.prior) >= diagrams_.size())
            return *error = "The index of the prior diagram is " + text(*s.prior) + ", but there are only " + std::to_string(diagrams_.size()) + " other diagrams", false;
        prior = &diagrams_[std::size_t(*s.prior)];
        if (from >= prior->flows.size())
            return *error = "The connection index to the source diagram is " + text(s.connect[0]) + ", but that diagram has only " +
                            std::to_string(prior->flows.size()) + " flows", false;
        if (to >= n)
            return *error = "The connection index to this diagram is " + text(s.connect[1]) + ", but this diagram has only " + std::to_string(n) + " flows", false;
        if (!prior->angles[from])
            return *error = "The connection cannot be made, which may occur if the magnitude of flow " + text(s.connect[0]) + " of diagram " + text(*s.prior) +
                            " is less than the specified tolerance", false;
        const double flowError = prior->flows[from] + flows[to];
        if (std::abs(flowError) >= set_.tolerance)
            return *error = "The scaled sum of the connected flows is " + support::pythonRepr(flowError) + ", which is not within the tolerance (" +
                            support::pythonRepr(set_.tolerance) + ")", false;
    }

    // which flows go in, and the angle of each arrow
    const auto isInput = [&](std::size_t i) { return flows[i] >= set_.tolerance; };
    const auto isOutput = [&](std::size_t i) { return !isInput(i) && flows[i] <= -set_.tolerance; };
    std::vector<std::optional<double>> angles(n);
    for (std::size_t i = 0; i < n; ++i) {
        const double orient = s.orientations[i];
        if (orient != 1 && orient != 0 && orient != -1)
            return *error = "The value of orientations[" + std::to_string(i) + "] is " + support::shortFloat(orient) + ", but it must be -1, 0, or 1", false;
        if (isInput(i)) angles[i] = orient == 1 ? kDown : orient == 0 ? kRight : kUp;
        else if (isOutput(i)) angles[i] = orient == 1 ? kUp : orient == 0 ? kRight : kDown;
    }
    if (prior && !angles[to]) return *error = "unsupported operand type(s) for -: 'int' and 'NoneType'", false;

    std::vector<double> lengths(n, 0.0);
    if (s.pathlengths) {
        if (s.pathlengths->size() != n)
            return *error = "The lengths of 'flows' (" + std::to_string(n) + ") and 'pathlengths' (" + std::to_string(s.pathlengths->size()) + ") are incompatible", false;
        lengths = *s.pathlengths;
    } else {
        // the arms on one side grow outwards from the trunk; the horizontal ones get 0, as in matplotlib (which looks
        // the angle up by the name RIGHT)
        double ur = s.pathlength, ul = s.pathlength, lr = s.pathlength, ll = s.pathlength;
        for (std::size_t i = 0; i < n; ++i) {
            if (angles[i] == kDown && isInput(i)) lengths[i] = ul, ul += scaled[i];
            else if (angles[i] == kUp && isOutput(i)) lengths[i] = ur, ur -= scaled[i];
        }
        for (std::size_t i = n; i-- > 0;) {
            if (angles[i] == kUp && isInput(i)) lengths[i] = ll, ll += scaled[i];
            else if (angles[i] == kDown && isOutput(i)) lengths[i] = lr, lr -= scaled[i];
        }
    }

    // the four corners, with smooth transitions along the trunk
    const double half = s.trunklength / 2.0, gap = set_.gap;
    Outlined ur = {{MOVETO, {gap - half, gain / 2.0}}, {LINETO, {(gap - half) / 2.0, gain / 2.0}}, {CURVE4, {(gap - half) / 8.0, gain / 2.0}},
                   {CURVE4, {(half - gap) / 8.0, -loss / 2.0}}, {LINETO, {(half - gap) / 2.0, -loss / 2.0}}, {LINETO, {half - gap, -loss / 2.0}}};
    Outlined ll = {{LINETO, {half - gap, loss / 2.0}}, {LINETO, {(half - gap) / 2.0, loss / 2.0}}, {CURVE4, {(half - gap) / 8.0, loss / 2.0}},
                   {CURVE4, {(gap - half) / 8.0, -gain / 2.0}}, {LINETO, {(gap - half) / 2.0, -gain / 2.0}}, {LINETO, {gap - half, -gain / 2.0}}};
    Outlined lr = {{LINETO, {half - gap, loss / 2.0}}};
    Outlined ul = {{LINETO, {gap - half, gain / 2.0}}};

    std::vector<Point> tips(n, Point{0, 0}), labels(n, Point{0, 0});
    const auto put = [&](std::size_t i, const std::pair<Point, Point>& made) { tips[i] = made.first, labels[i] = made.second; };
    for (std::size_t i = 0; i < n; ++i) {  // the top-side inputs and outputs from the middle outwards
        if (angles[i] == kDown && isInput(i)) put(i, addInput(ul, *angles[i], scaled[i], lengths[i]));
        else if (angles[i] == kUp && isOutput(i)) put(i, addOutput(ur, *angles[i], scaled[i], lengths[i]));
    }
    for (std::size_t i = n; i-- > 0;) {  // the bottom-side ones
        if (angles[i] == kUp && isInput(i)) put(i, addInput(ll, *angles[i], scaled[i], lengths[i]));
        else if (angles[i] == kDown && isOutput(i)) put(i, addOutput(lr, *angles[i], scaled[i], lengths[i]));
    }
    bool leftInput = false, rightOutput = false;
    for (std::size_t i = n; i-- > 0;) {  // the left-side inputs, from the bottom upwards
        if (angles[i] != kRight || !isInput(i)) continue;
        if (!leftInput && ll.back().at[0] > ul.back().at[0]) ll.push_back({LINETO, {ul.back().at[0], ll.back().at[1]}});
        leftInput = true;
        put(i, addInput(ll, *angles[i], scaled[i], lengths[i]));
    }
    for (std::size_t i = 0; i < n; ++i) {  // the right-side outputs, from the top downwards
        if (angles[i] != kRight || !isOutput(i)) continue;
        if (!rightOutput && ur.back().at[0] < lr.back().at[0]) ur.push_back({LINETO, {lr.back().at[0], ur.back().at[1]}});
        rightOutput = true;
        put(i, addOutput(ur, *angles[i], scaled[i], lengths[i]));
    }
    if (!leftInput) ul.pop_back(), ll.pop_back();     // the angled hole is not wanted
    if (!rightOutput) lr.pop_back(), ur.pop_back();

    // the subpaths together, clockwise from the upper right
    Outlined path = ur;
    const auto reversed = [&](const Outlined& part) {  // _revert
        unsigned char code = LINETO;
        for (std::size_t i = part.size(); i-- > 0;) path.push_back({code, part[i].at}), code = part[i].code;
    };
    reversed(lr);
    path.insert(path.end(), ll.begin(), ll.end());
    reversed(ul);
    path.push_back({CLOSEPOLY, ur[0].at});

    const auto moved = [](const transforms::Affine2D& t, Point& p) { p = transforms::apply(t.matrix(), p[0], p[1]); };
    const auto each = [&](const transforms::Affine2D& t, bool withTips) {
        if (withTips) for (Point& p : tips) moved(t, p);
        for (Point& p : labels) moved(t, p);
        for (Vertex& v : path) moved(t, v.at);
    };
    Point center = {0, 0};
    if (prior) rotation = *prior->angles[from] - *angles[to];
    if (prior || rotation != 0) {
        for (auto& angle : angles)
            if (angle) angle = *angle + rotation;
        transforms::Affine2D rotate;
        rotate.rotateDeg(rotation * 90);
        each(rotate, true);
    }
    if (prior) {
        center = {prior->tips[from][0] - tips[to][0], prior->tips[from][1] - tips[to][1]};
        transforms::Affine2D translate;
        translate.translate(center[0], center[1]);
        each(translate, true);
    }

    const auto reach = [&](const Point& p) {
        extent_ = {std::min(p[0], extent_[0]), std::max(p[0], extent_[1]), std::min(p[1], extent_[2]), std::max(p[1], extent_[3])};
    };
    *out = Outline();
    for (const Vertex& v : path) reach(v.at), out->vertices.push_back(v.at), out->codes.push_back(v.code);
    for (const Point& p : labels) reach(p);
    out->labels = std::move(labels), out->angles = angles, out->center = center;
    diagrams_.push_back({flows, std::move(angles), std::move(tips)});
    return true;
}

}  // namespace calculate_plot::engine
