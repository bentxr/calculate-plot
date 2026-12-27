// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/axes3d.py (Axes3D), axis3d.py (Axis) and art3d.py (_norm_text_angle).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/axes3d.hpp"

#include "engine/artist3d.hpp"
#include "engine/axes.hpp"
#include "engine/figure.hpp"
#include "support/python_sort.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::engine {

using proj3d::Vec3;

namespace {

constexpr const char* kNames[] = {"x", "y", "z"};
// Axis._PLANES: the corners of the cube in each plane, two for each axis
constexpr std::size_t kPlanes[6][4] = {{0, 3, 7, 4}, {1, 2, 6, 5}, {0, 1, 5, 4}, {3, 2, 6, 7}, {0, 1, 2, 3}, {4, 5, 6, 7}};
// Axis._AXINFO: 'tickdir' and 'juggled'
constexpr std::size_t kTickdir[] = {1, 0, 0}, kJuggled[3][3] = {{1, 0, 2}, {0, 1, 2}, {0, 2, 1}};

double degrees(double radians) { return radians * (180.0 / 3.14159265358979323846); }  // np.rad2deg

// _move_from_center, but along the axis itself
Vec3 away(const Vec3& at, const Vec3& centers, const Vec3& deltas, std::size_t which) {
    Vec3 out = at;
    for (std::size_t i = 0; i < 3; ++i)
        if (i != which) out[i] = at[i] + std::copysign(1.0, at[i] - centers[i]) * deltas[i];
    return out;
}

std::size_t characters(const std::string& s) {
    return std::size_t(std::count_if(s.begin(), s.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
}

// The rcParams that go by the name of the axis; z takes those of x
std::string tickParams(std::size_t which, const char* what) { return std::string(which == 1 ? "ytick." : "xtick.") + what; }

}  // namespace

Axes3DState::Axes3DState(Axes& owner) : owner_(owner) {
    const rc::Params& rc = owner.rc();
    setBoxAspect(std::nullopt, 1);
    for (std::size_t i = 0; i < 3; ++i) {
        Part& p = parts_[i];
        p.axes = std::make_unique<Axes>(rc, owner.figure, owner.position, std::nullopt);
        p.axes->clipsGrid = i < 2;  // (Axes.clear gives the patch to the x and y axis alone)
        p.axes->xaxis->resetTicks();
        p.axes->bbox = owner.bbox;
        p.axes->transAxes = owner.transAxes;
        p.line = std::make_unique<Line2D>(rc, std::vector<double>{0, 0}, std::vector<double>{0, 0});
        const bool classic = rc.boolean("_internal.classic_mode");  // (which has lines of its own)
        p.line->setLinewidth(classic ? 0.75 : rc.number("axes.linewidth"));
        p.line->color = classic ? colors::Spec(std::string("black")) : colors::Spec(rc.text("axes.edgecolor"));
        p.line->antialiased = true;
        p.line->transform = owner.transData;
        p.pane = std::make_unique<Polygon>(rc, std::vector<double>{0, 0, 0, 1}, false);
        p.pane->transform = owner.transData;
        p.gridlines = std::make_unique<LineCollection>(rc, std::vector<std::vector<std::array<double, 2>>>());
        p.gridlines->transform = owner.transData;
        p.gridlines->setEdgecolor(ColorArg::of(classic ? colors::Spec(std::vector<double>{0.9, 0.9, 0.9, 1}) : colors::specOf(rc.value("grid.color"))));
        p.gridlines->setLinewidths({classic ? 1.0 : rc.number("grid.linewidth")});
        p.gridlines->setLinestyles({classic ? std::string("-") : rc.text("grid.linestyle")});
        if (classic) p.tickWidth = {rc.number("lines.linewidth"), rc.number("lines.linewidth")};
        else p.tickWidth = {rc.number(tickParams(i, "major.width")), rc.number(tickParams(i, "minor.width"))};
        p.gridlines->groupName = "Line3DCollection";
        std::string error;
        setPaneColor(i, colors::toRgba(colors::specOf(rc.value(std::string("axes3d.") + kNames[i] + "axis.panecolor")), std::nullopt, rc, &error).value_or(colors::Rgba{}));
    }
}

Axes3DState::~Axes3DState() = default;

Axis& Axes3DState::axis(std::size_t which) { return *parts_[which].axes->xaxis; }

void Axes3DState::setPaneColor(std::size_t which, const colors::Rgba& color) {
    options[which].paneColor = color;
    Polygon& pane = *parts_[which].pane;
    const colors::Spec spec = std::vector<double>(color.begin(), color.end());
    pane.setEdgecolor(spec);
    pane.setFacecolor(spec);
    pane.setAlpha(color[3]);
}

void Axes3DState::setBoxAspect(const std::optional<Vec3>& given, double zoom) {
    Vec3 a = given.value_or(Vec3{4, 4, 3});
    const double length = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), factor = 1.8294640721620434 * 25 / 24 * zoom / length;
    for (double& v : a) v *= factor;
    for (std::size_t i = 0; i < 3; ++i) view.boxAspect[(i + 5 - std::size_t(view.vertical)) % 3] = a[i];  // (np.roll, the contrary way)
}

void Axes3DState::setView(double elev, double azim, double roll, int vertical, bool shared) {
    const std::vector<Axes3DState*> all = shared && viewers_ ? *viewers_ : std::vector<Axes3DState*>{this};
    view.distance = 10;  // (its own alone)
    for (Axes3DState* one : all) one->view.elev = elev, one->view.azim = azim, one->view.roll = roll, one->view.vertical = vertical;
}

void Axes3DState::shareView(Axes3DState& other) {
    viewOf = &other;
    if (!other.viewers_) other.viewers_ = std::make_shared<std::vector<Axes3DState*>>(std::vector<Axes3DState*>{&other});
    if (viewers_ == other.viewers_) return;
    for (Axes3DState* one : viewers_ ? *viewers_ : std::vector<Axes3DState*>{this}) {  // (Grouper.join: the two groups are one)
        other.viewers_->push_back(one);
        if (one != this) one->viewers_ = other.viewers_;
    }
    viewers_ = other.viewers_;
}

void Axes3DState::setAspect(const std::string& aspect, const std::vector<std::size_t>& equal, bool datalim) {
    boxAdjusts_ = !datalim;
    std::array<std::array<double, 2>, 3> v{};
    for (std::size_t i = 0; i < 3; ++i) v[i] = axis(i).viewInterval();
    if (aspect_ == "auto" && aspect != "auto")
        for (std::size_t i = 0; i < 3; ++i) restore[i] = v[i];
    aspect_ = aspect;
    // set_xlim3d(low, high, auto=True), with what the limits given to it add
    const auto limits = [&](std::size_t i, double low, double high) {
        Axes& a = holder(i);
        if (a.limitMargin() > 0) std::tie(low, high) = a.widenedLimits(axis(i), low, high, a.limitMargin());
        axis(i).setLim(low, high, true);
    };
    if (aspect == "auto") {
        if (boxAdjusts_) return setBoxAspect(std::nullopt, 1);
        const auto back = restore;
        for (std::size_t i = 0; i < 3; ++i)
            if (back[i]) limits(i, (*back[i])[0], (*back[i])[1]);
        restore = {};
        return;
    }
    Vec3 ptp{}, box = view.boxAspect;
    for (std::size_t i = 0; i < 3; ++i) ptp[i] = std::max(v[i][0], v[i][1]) - std::min(v[i][0], v[i][1]);
    if (datalim) {
        double scale = -std::numeric_limits<double>::infinity();
        for (const std::size_t i : equal) scale = std::max(scale, ptp[i] / box[i]);
        for (const std::size_t i : equal) {
            const double mean = (v[i][0] + v[i][1]) / 2, delta = scale * box[i];
            limits(i, mean - delta / 2., mean + delta / 2.);
        }
        return;
    }
    for (const std::size_t i : equal) box[i] = ptp[i];
    if (equal.size() == 2) {
        const std::size_t other = 3 - equal[0] - equal[1];
        const auto diagonal = [&](const Vec3& s) { return std::sqrt(s[equal[0]] * s[equal[0]] + s[equal[1]] * s[equal[1]]); };
        box[other] *= diagonal(box) / diagonal(view.boxAspect);
    }
    setBoxAspect(box, 1);
}

void Axes3DState::marginsOfXY(Axes& z) {
    const double margin = 0.05 * 10 / 11;
    z.dataLim->setPoints({margin, 0, 1 - margin, 1});
    z.xmargin = holder(0).xmargin;
}

void Axes3DState::clearAll() {
    const auto pane = owner_.viewLim->points();
    owner_.clear();
    owner_.axisOn = false;
    for (Axis* a : {owner_.xaxis.get(), owner_.yaxis.get()}) a->autoscaleOn = false;
    owner_.viewLim->setPoints(pane);  // (set_xlim(0, 1) is of the data here)
    for (std::size_t i = 0; i < 3; ++i) holder(i).clear();
    leastOfLines_ = std::numeric_limits<double>::infinity();
    axisOn = true;
    clear();
}

void Axes3DState::clear() {
    const rc::Params& rc = owner_.rc();
    const double margin = 0.05 * 10 / 11;
    for (std::size_t i = 0; i < 3; ++i) {
        Axes& a = holder(i);
        a.xmargin = i == 0 ? rc.number("axes.xmargin") : i == 1 ? rc.number("axes.ymargin") : std::isinf(view.focalLength) ? rc.number("axes.zmargin") : 0;
        a.dataLim->setPoints(i < 2 ? std::array<double, 4>{margin, 0, 1 - margin, 1} : std::array<double, 4>{0, 0, 1, 1});
        a.ofThreeD = true;
        a.autoscaleView(true, false);
    }
    drawGrid = rc.boolean("axes3d.grid");
}

proj3d::Projection Axes3DState::projectionOf(const proj3d::View& seen) {
    std::array<double, 6> limits{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto v = axis(i).viewInterval();
        limits[2 * i] = axis(i).scaleForward(v[0]), limits[2 * i + 1] = axis(i).scaleForward(v[1]);
    }
    for (std::size_t i = 0; i < 6; i += 2)
        if (!std::isfinite(limits[i + 1] - limits[i])) support::noteRaised("Axis limits cannot be NaN or Inf");
    for (const double side : seen.boxAspect)
        if (side == 0) support::noteRaised("Singular matrix");  // (np.linalg.inv of it)
    return proj3d::projection(seen, limits);
}

const proj3d::Matrix4& Axes3DState::project() {
    projection = projectionOf(view);
    projected_ = true;
    return projection.matrix;
}

std::vector<Vec3> Axes3DState::onPane(const std::vector<Vec3>& data) {
    std::vector<Vec3> scaled = data;
    for (Vec3& p : scaled)
        for (std::size_t i = 0; i < 3; ++i) p[i] = axis(i).scaleForward(p[i]);
    return proj3d::transform(scaled, projection.matrix);
}

double Axes3DState::textAngle(double a) {  // to (-90, 90]
    a = std::fmod(a + 180, 180);
    if (a < 0) a += 180;
    return a > 90 ? a - 180 : a;
}

bool Axes3DState::drawable(const Vec3& at) {
    for (std::size_t i = 0; i < 3; ++i) {
        const Axis& a = axis(i);
        if (!std::isfinite(at[i]) || (a.logScale() && !(at[i] > 0)) || (a.scale() == "logit" && !(0 < at[i] && at[i] < 1))) return false;
    }
    return true;
}

bool Axes3DState::inView(const Vec3& at) {
    const Vec3 low = bound(0), high = bound(1);
    for (std::size_t i = 0; i < 3; ++i)
        if (at[i] < low[i] || at[i] > high[i]) return false;
    return true;
}

std::vector<Vec3> Axes3DState::inFront(const std::vector<Vec3>& data, bool clip) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const Vec3 low = bound(0), high = bound(1);
    std::vector<Vec3> from = data;
    for (Vec3& p : from) {
        bool shown = drawable(p);
        for (std::size_t i = 0; i < 3 && clip; ++i) shown = shown && !(p[i] < low[i] || p[i] > high[i]);
        if (!shown) p = {nan, nan, nan};
    }
    std::vector<Vec3> out = onPane(from);
    if (!std::isinf(view.focalLength))
        for (Vec3& p : out)
            if (!(-1 <= p[0] && p[0] <= 1 && -1 <= p[1] && p[1] <= 1 && p[2] <= 0)) p = {nan, nan, nan};
    return out;
}

void Axes3DState::autoscale(const std::vector<Vec3>& data, bool had) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    std::array<std::vector<std::array<double, 2>>, 3> along;
    const auto valid = [&](std::size_t i, double v) {
        const Axis& a = axis(i);
        return !std::isfinite(v) || (a.logScale() && !(v > 0)) || (a.scale() == "logit" && !(0 < v && v < 1)) ? nan : v;
    };
    for (const Vec3& p : data) {
        const double x = valid(0, p[0]), y = valid(1, p[1]);  // (x and y as points: one that lacks either counts for neither)
        along[0].push_back({x, y}), along[1].push_back({y, x}), along[2].push_back({valid(2, p[2]), 1});
    }
    for (std::size_t i = 0; i < 3; ++i) {
        Axes& a = holder(i);
        a.ignoreExistingDataLimits_ = !had;
        a.updateDatalim(along[i], true, false);
        a.minpos[0] = leastOfLines_;
        a.autoscaleViewNow(std::nullopt, true, false);
    }
}

void Axes3DState::autoscaleApart(const std::array<std::vector<double>, 3>& data, bool had) {
    if (data[0].size() == data[1].size() && data[1].size() == data[2].size()) {
        std::vector<Vec3> points;
        for (std::size_t i = 0; i < data[0].size(); ++i) points.push_back({data[0][i], data[1][i], data[2][i]});
        return autoscale(points, had);
    }
    for (std::size_t i = 0; i < 3; ++i) {
        const Axis& of = axis(i);
        std::vector<std::array<double, 2>> along;
        for (const double v : data[i])
            along.push_back({!std::isfinite(v) || (of.logScale() && !(v > 0)) || (of.scale() == "logit" && !(0 < v && v < 1)) ? std::numeric_limits<double>::quiet_NaN() : v, 1});
        Axes& a = holder(i);
        a.ignoreExistingDataLimits_ = !had;
        a.updateDatalim(along, true, false);
        a.minpos[0] = leastOfLines_;
        a.autoscaleViewNow(std::nullopt, true, false);
    }
}

std::array<double, 3> Axes3DState::paneLocations() {
    const Corners c = corners();
    return {c.highs[0] ? c.maxs[0] : c.mins[0], c.highs[1] ? c.maxs[1] : c.mins[1], c.highs[2] ? c.maxs[2] : c.mins[2]};
}

Vec3 Axes3DState::projected(const Vec3& at) const { return proj3d::transform({at}, projection.matrix)[0]; }

void Axes3DState::lineAdded(const std::vector<double>& x, const std::vector<double>& y) {
    for (std::size_t i = 0; i < x.size() && i < y.size(); ++i)
        if (std::isfinite(x[i]) && std::isfinite(y[i]) && x[i] > 0) leastOfLines_ = std::min(leastOfLines_, x[i]);
}

void Axes3DState::projectArtists() {
    std::vector<Artist*> deep;
    std::vector<double> depths;
    for (auto& child : owner_.children) {
        if (!child->in3d || !child->visible) continue;
        const double depth = child->in3d->project(*child, *this);
        if (dynamic_cast<Collection*>(child.get()) || dynamic_cast<Patch*>(child.get())) deep.push_back(child.get()), depths.push_back(depth);
    }
    if (!computedZorder) return;
    double collections = 0;
    for (std::size_t i = 0; i < 3; ++i) collections = std::max(collections, axis(i).zorder + 1);
    double patches = collections;
    for (const std::size_t i : support::pythonSorted(depths, true)) deep[i]->zorder = dynamic_cast<Collection*>(deep[i]) ? collections++ : patches++;
}

Vec3 Axes3DState::bound(std::size_t end) {
    Vec3 out{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto v = axis(i).viewInterval();
        out[i] = end == 0 ? std::min(v[0], v[1]) : std::max(v[0], v[1]);
    }
    return out;
}

Axes3DState::Corners Axes3DState::corners() {
    Corners c;
    const Vec3 low = bound(0), high = bound(1);
    for (std::size_t i = 0; i < 3; ++i) {
        const double a = axis(i).scaleForward(low[i]), b = axis(i).scaleForward(high[i]);
        c.mins[i] = std::min(a, b), c.maxs[i] = std::max(a, b);
    }
    std::vector<Vec3> cube;
    for (const double z : {low[2], high[2]})
        for (const auto& [x, y] : {std::pair(low[0], low[1]), std::pair(high[0], low[1]), std::pair(high[0], high[1]), std::pair(low[0], high[1])}) cube.push_back({x, y, z});
    c.cube = onPane(cube);
    std::array<bool, 3> equal{};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto mean = [&](const std::size_t (&plane)[4]) { return (((c.cube[plane[0]][2] + c.cube[plane[1]][2]) + c.cube[plane[2]][2]) + c.cube[plane[3]][2]) / 4; };
        const double first = mean(kPlanes[2 * i]), second = mean(kPlanes[2 * i + 1]);
        c.highs[i] = first < second;
        equal[i] = std::abs(first - second) <= std::numeric_limits<double>::epsilon();
    }
    if (equal[0] + equal[1] + equal[2] == 2) {  // seen along an axis
        if (!equal[2]) c.highs = {true, true, c.highs[2]};
        else if (!equal[1]) c.highs = {true, c.highs[1], false};
        else c.highs = {c.highs[0], false, false};
    }
    return c;
}

std::vector<Axes3DState::Edge> Axes3DState::edges(std::size_t which, const Corners& c, const std::string& position) const {
    Vec3 near{}, far{};  // minmax (where the planes meet) and maxmin (the corner next to the camera)
    for (std::size_t i = 0; i < 3; ++i) near[i] = c.highs[i] ? c.maxs[i] : c.mins[i], far[i] = c.highs[i] ? c.mins[i] : c.maxs[i];
    // which of the two an axis starts from, for each vertical axis
    static constexpr bool kReversed[3][3] = {{false, true, true}, {true, true, false}, {false, false, false}};
    const bool reversed = kReversed[view.vertical][which];
    const Vec3 &from = reversed ? far : near, &to = reversed ? near : far;
    const auto& j = kJuggled[which];
    const auto edge = [&](const std::string& side) {
        Edge e{from, {}, side};
        if ((side == "lower" && to[j[2]] < from[j[2]]) || (side == "upper" && to[j[2]] > from[j[2]])) e.from[j[2]] = to[j[2]];
        else e.from[j[0]] = to[j[0]];
        e.to = e.from;
        e.to[j[1]] = to[j[1]];
        return e;
    };
    if (position == "default") return {edge("default")};
    std::vector<Edge> out;
    if (position == "lower" || position == "both") out.push_back(edge("lower"));
    if (position == "upper" || position == "both") out.push_back(edge("upper"));
    return out;
}

std::size_t Axes3DState::tickDirection(std::size_t which, const std::string& position) const {
    std::array<std::size_t, 3> base{kTickdir[0], kTickdir[1], kTickdir[2]};
    const auto mod = [](double a) {
        const double m = std::fmod(a, 360);
        return m < 0 ? m + 360 : m;
    };
    const bool above = mod(view.elev + 180) - 180 >= 0, front = mod(view.azim) < 180;
    if (position == "upper") base = {above ? std::size_t(2) : 1, above ? std::size_t(2) : 0, front ? std::size_t(1) : 0};
    else if (position == "lower") base = {above ? std::size_t(1) : 2, above ? std::size_t(0) : 2, front ? std::size_t(0) : 1};
    const std::size_t turn = std::size_t(view.vertical) + 1;  // (vertical - 2, not less than 0)
    return (base[(which + 6 - turn) % 3] + turn) % 3;
}

void Axes3DState::drawPane(std::size_t which, const Corners& c, Renderer& renderer) {
    const Axis& a = axis(which);
    renderer.openGroup("pane3d", a.gid);
    std::vector<double> xy;
    for (const std::size_t corner : kPlanes[2 * which + (c.highs[which] ? 1 : 0)]) xy.push_back(c.cube[corner][0]), xy.push_back(c.cube[corner][1]);
    parts_[which].pane->setXY(std::move(xy));
    parts_[which].pane->draw(renderer);
    renderer.closeGroup("pane3d");
}

void Axes3DState::drawGridOf(std::size_t which, const Corners& c, Renderer& renderer) {
    if (!drawGrid) return;
    Axis& a = axis(which);
    renderer.openGroup("grid3d", a.gid);
    const std::vector<Tick*> ticks = a.updateTicks();
    if (!ticks.empty()) {
        const Vec3 low = bound(0), high = bound(1);
        Vec3 near{}, far{};
        for (std::size_t i = 0; i < 3; ++i) near[i] = c.highs[i] ? high[i] : low[i], far[i] = c.highs[i] ? low[i] : high[i];
        const std::size_t before = (which + 1) % 3, after = (which + 2) % 3;  // index - 2, index - 1
        std::vector<Vec3> points;
        for (const Tick* t : ticks) {
            Vec3 at = near;
            at[which] = t->loc();
            Vec3 first = at, last = at;
            first[before] = far[before], last[after] = far[after];
            points.insert(points.end(), {first, at, last});
        }
        points = onPane(points);
        std::vector<std::vector<std::array<double, 2>>> segments;
        for (std::size_t i = 0; i < points.size(); i += 3) segments.push_back({{points[i][0], points[i][1]}, {points[i + 1][0], points[i + 1][1]}, {points[i + 2][0], points[i + 2][1]}});
        LineCollection& lines = *parts_[which].gridlines;
        lines.setSegments(segments);
        lines.draw(renderer);
    }
    renderer.closeGroup("grid3d");
}

void Axes3DState::place(std::size_t which, const Corners& c, const std::function<void(const Placed&)>& then) {
    Axis& a = axis(which);
    Vec3 centers{}, deltas{}, points{}, labelDeltas{};
    const auto size = owner_.bbox->points();
    const auto inches = owner_.figure.dpiScaleTrans->inverted()->transform(size[2] - size[0], size[3] - size[1]);
    const double perPoint = 48 / (72. * inches[0] + 72. * inches[1]);
    for (std::size_t i = 0; i < 3; ++i) {
        centers[i] = 0.5 * (c.maxs[i] + c.mins[i]), deltas[i] = (c.maxs[i] - c.mins[i]) * 0.08;
        points[i] = perPoint * deltas[i], labelDeltas[i] = (a.labelpad + 21.) * perPoint * deltas[i];
    }
    const auto alone = [&](const Vec3& p) { return proj3d::transform({p}, projection.matrix)[0]; };
    const auto direction = [&](const std::vector<Vec3>& ends) {
        const auto from = owner_.transAxes->transform(ends[0][0], ends[0][1]), to = owner_.transAxes->transform(ends[1][0], ends[1][1]);
        return textAngle(degrees(std::atan2(to[1] - from[1], to[0] - from[0])));
    };
    for (const Edge& e : edges(which, c, options[which].tickPosition)) {
        const std::vector<Vec3> ends = proj3d::transform({e.from, e.to}, projection.matrix);
        Line2D& line = *parts_[which].line;
        line.setData({ends[0][0], ends[1][0]}, {ends[0][1], ends[1][1]});
        // the ticks
        const std::vector<Tick*> ticks = a.updateTicks();
        const std::size_t to = tickDirection(which, e.position);
        const double delta = c.highs[to] ? deltas[to] : -deltas[to], out = e.from[to] + 0.1 * delta, in = e.from[to] - 0.2 * delta;
        for (Tick* t : ticks) {
            Vec3 at = e.from;
            at[which] = a.scaleForward(t->loc());
            at[to] = out;
            const Vec3 one = alone(at);
            at[to] = in;
            const Vec3 two = alone(at);
            at[to] = e.from[to];
            Vec3 pad{};
            for (std::size_t i = 0; i < 3; ++i) pad[i] = (t->basePad() + 8.) * points[i];
            const Vec3 label = alone(away(at, centers, pad, which));
            for (Text* text : {&t->label1, &t->label2}) text->x = label[0], text->y = label[1], text->transform = owner_.transData;
            t->tick1line.visible = true, t->tick2line.visible = false;
            std::string none;
            t->tick1line.setLinestyle("-", &none);
            t->tick1line.setMarker("", &none);
            t->tick1line.setData({one[0], two[0]}, {one[1], two[1]});
            t->tick1line.setLinewidth(parts_[which].tickWidth[t->isMajor ? 0 : 1]);
            t->gridline.setData({0}, {0});
            for (Line2D* l : {&t->tick1line, &t->tick2line, &t->gridline}) l->transform = owner_.transData;
        }
        // the offset of the numbers
        const bool atStart = kJuggled[which][2] == 2;
        const Vec3 place = alone(away(atStart ? e.from : e.to, centers, labelDeltas, which)), center = alone(centers), &end = ends[atStart ? 0 : 1];
        Text& offset = a.offsetText;
        offset.text = a.offsetString();
        offset.x = place[0], offset.y = place[1];
        offset.transform = owner_.transData;
        offset.setRotation(direction(ends));
        offset.rotationMode = "anchor";
        const bool even = (c.highs[0] + c.highs[1] + c.highs[2]) % 2 == 0;
        const std::size_t base = kTickdir[which];
        if (center[base] > end[base]) {
            const bool right = center[which] <= end[which] && even && !(!c.highs[0] && c.highs[1] && c.highs[2] && which > 0);
            offset.horizontalAlignment = right ? "right" : "left";
        } else {
            offset.horizontalAlignment = center[which] > end[which] && even && which != 2 ? "left" : "right";
        }
        offset.verticalAlignment = "center";
        then({&line, &ticks, &offset, nullptr});
    }
    Text& label = a.label;
    if (!label.visible || label.text.empty()) return;
    for (const Edge& e : edges(which, c, options[which].labelPosition)) {
        const std::vector<Vec3> ends = proj3d::transform({e.from, e.to}, projection.matrix);
        Vec3 middle{};
        for (std::size_t i = 0; i < 3; ++i) middle[i] = 0.5 * (e.from[i] + e.to[i]);
        const Vec3 at = alone(away(middle, centers, labelDeltas, which));
        label.x = at[0], label.y = at[1];
        label.transform = owner_.transData;
        if (options[which].rotateLabel.value_or(characters(label.text) > 4)) label.setRotation(direction(ends));
        label.verticalAlignment = label.horizontalAlignment = "center";
        label.rotationMode = "anchor";
        then({nullptr, nullptr, nullptr, &label});
    }
}

void Axes3DState::drawAxis(std::size_t which, const Corners& c, Renderer& renderer) {
    renderer.openGroup("axis3d", axis(which).gid);  // (visible or not: Axis.draw does not ask)
    place(which, c, [&](const Placed& p) {
        if (p.line) p.line->draw(renderer);
        if (p.ticks)
            for (Tick* t : *p.ticks) t->draw(renderer);
        for (Text* t : {p.offset, p.label})
            if (t) t->draw(renderer);
    });
    renderer.closeGroup("axis3d");
}

std::optional<transforms::Bbox> Axes3DState::tightbbox(std::size_t which, Renderer& renderer, bool forLayoutOnly) {
    Axis& a = axis(which);
    if (!a.visible) return std::nullopt;
    if (!projected_) project();  // (one that is there stays until the next drawing, though the view has changed)
    std::vector<transforms::Bbox> boxes;
    place(which, corners(), [&](const Placed& p) {
        if (p.ticks) {
            const auto [first, second] = a.ticklabelBboxes(*p.ticks, renderer);
            boxes.insert(boxes.end(), first.begin(), first.end());
            boxes.insert(boxes.end(), second.begin(), second.end());
        }
        if (p.line && p.line->visible) boxes.push_back(p.line->windowExtent(renderer.dpi()));
        if (p.offset && p.offset->visible && !p.offset->text.empty()) boxes.push_back(p.offset->windowExtent(renderer));
        if (p.label && !forLayoutOnly) boxes.push_back(p.label->windowExtent(renderer));
    });
    if (boxes.empty()) return std::nullopt;
    return transforms::unionOf(boxes);
}

void Axes3DState::drawAxes(Renderer& renderer) {
    if (!axisOn) return;
    const Corners c = corners();
    for (std::size_t i = 0; i < 3; ++i) drawPane(i, c, renderer);
    for (std::size_t i = 0; i < 3; ++i) drawGridOf(i, c, renderer);
    for (std::size_t i = 0; i < 3; ++i) drawAxis(i, c, renderer);
}

}  // namespace calculate_plot::engine
