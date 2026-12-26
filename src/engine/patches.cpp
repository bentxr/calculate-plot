// Derived from Matplotlib 3.11.2: lib/matplotlib/patches.py (Patch, RegularPolygon, CirclePolygon, Arrow,
// FancyArrow, Ellipse, Circle, Arc, Annulus), lib/matplotlib/path.py (the unit shapes of Path).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/patches.hpp"

#include "agg/path_queries.h"
#include "engine/lines.hpp"
#include "support/pynum.hpp"
#include "support/raised.hpp"

#include <algorithm>
#include <cmath>
#include <set>

namespace calculate_plot::engine {

namespace {

constexpr double kPi = 3.141592653589793;
double radiansOf(double degrees) { return degrees * (kPi / 180.0); }
double modulo(double a, double b) { return support::divmod(a, b).second; }
double degreesOf(double radians) { return radians * (180.0 / kPi); }

const double MAGIC = 0.2652031, SQRTHALF = std::sqrt(0.5), MAGIC45 = SQRTHALF * MAGIC;

}  // namespace

namespace shapes {

Path regularPolygon(int vertices, const rc::Params& rc) {
    std::vector<double> v;
    for (int i = 0; i <= vertices; ++i) {
        const double theta = (2 * kPi / vertices) * i + kPi / 2;
        v.push_back(std::cos(theta)), v.push_back(std::sin(theta));
    }
    return Path::make(std::move(v), {}, rc, true);
}

Path regularStar(int vertices, double innerCircle, const rc::Params& rc) {
    const int ns2 = vertices * 2;
    std::vector<double> v;
    for (int i = 0; i <= ns2; ++i) {
        const double theta = 2 * kPi / ns2 * i + kPi / 2.0, r = i % 2 ? innerCircle : 1.0;
        v.push_back(r * std::cos(theta)), v.push_back(r * std::sin(theta));
    }
    return Path::make(std::move(v), {}, rc, true);
}

Path circle(double cx, double cy, double radius, const rc::Params& rc) {
    std::vector<double> v = *unitCirclePath().vertices;
    for (std::size_t i = 0; i + 1 < v.size(); i += 2) v[i] = v[i] * radius + cx, v[i + 1] = v[i + 1] * radius + cy;
    return Path::make(std::move(v), *unitCirclePath().codes, rc);
}

Path circleRightHalf(const rc::Params& rc) {
    std::vector<double> v{0.0, -1.0, MAGIC, -1.0, SQRTHALF - MAGIC45, -SQRTHALF - MAGIC45, SQRTHALF, -SQRTHALF,
                          SQRTHALF + MAGIC45, -SQRTHALF + MAGIC45, 1.0, -MAGIC, 1.0, 0.0, 1.0, MAGIC,
                          SQRTHALF + MAGIC45, SQRTHALF - MAGIC45, SQRTHALF, SQRTHALF, SQRTHALF - MAGIC45, SQRTHALF + MAGIC45,
                          MAGIC, 1.0, 0.0, 1.0, 0.0, -1.0};
    std::vector<unsigned char> codes(14, CURVE4);
    codes.front() = MOVETO, codes.back() = CLOSEPOLY;
    return Path::make(std::move(v), std::move(codes), rc);
}

Path arc(double theta1, double theta2, std::optional<int> n, bool wedge, const rc::Params& rc) {
    std::vector<double> v;
    std::vector<unsigned char> codes;
    Path::arcData(theta1, theta2, &v, &codes, n);
    if (wedge) {
        v.insert(v.begin(), {0, 0});
        v.insert(v.end(), {0, 0, 0, 0});
        codes.front() = LINETO;
        codes.insert(codes.begin(), MOVETO);
        codes.insert(codes.end(), {LINETO, CLOSEPOLY});
    }
    return Path::make(std::move(v), std::move(codes), rc);
}

}  // namespace shapes

Path PlainPatch::path() const {
    support::noteRaised("Derived must override");
    return Path::make({}, {}, rc_);
}

RegularPolygon::RegularPolygon(const rc::Params& rc, double cx, double cy, int vertices, double radius, double orientation)
    : Patch(rc), cx_(cx), cy_(cy), radius_(radius), orientation_(orientation), path_(shapes::regularPolygon(vertices, rc)) {}

transforms::TransformPtr RegularPolygon::patchTransform() const {
    auto t = std::make_shared<transforms::Affine2D>();
    t->scale(radius_);
    t->rotate(orientation_);
    t->translate(cx_, cy_);
    return t;
}

Arrow::Arrow(const rc::Params& rc, double x0, double y0, double dx0, double dy0, double w)
    : Patch(rc), x(x0), y(y0), dx(dx0), dy(dy0), width(w),
      path_(Path::make({0.0, 0.1, 0.0, -0.1, 0.8, -0.1, 0.8, -0.3, 1.0, 0.0, 0.8, 0.3, 0.8, 0.1, 0.0, 0.1}, {}, rc, true)) {}

transforms::TransformPtr Arrow::patchTransform() const {
    auto t = std::make_shared<transforms::Affine2D>();
    t->scale(std::hypot(dx, dy), width);
    t->rotate(std::atan2(dy, dx));
    t->translate(x, y);
    return t;
}

std::vector<double> FancyArrow::vertices(const Shape& s) {
    const double hw = s.headWidth ? *s.headWidth : 3 * s.width;
    const double hl = s.headLength ? *s.headLength : 1.5 * hw;
    const double distance = std::hypot(s.dx, s.dy);
    const double length = s.includesHead ? distance : distance + hl;
    std::vector<std::array<double, 2>> left{
        {0.0, 0.0}, {-hl, -hw / 2}, {-hl * (1 - s.overhang), -s.width / 2}, {-length, -s.width / 2}, {-length, 0}};
    if (!s.includesHead)
        for (auto& p : left) p[0] += hl;
    if (s.startsAtZero)
        for (auto& p : left) p[0] += hl / 2;
    std::vector<std::array<double, 2>> coords = left, right;
    for (const auto& p : left) right.push_back({p[0], p[1] * -1});
    if (s.half == "right") {
        coords = right;
    } else if (s.half != "left") {
        coords.pop_back();
        for (std::size_t k = right.size() - 1; k-- > 0;) coords.push_back(right[k]);
    }
    double cx = 0, sx = 1;
    if (distance != 0) cx = s.dx / distance, sx = s.dy / distance;
    // np.dot(coords, [[cx, sx], [-sx, cx]]) as BLAS's dgemm sums (fused, from +0.0), then the tip's position
    std::vector<double> xy;
    for (const auto& p : coords) {
        const double u = std::fma(p[1], -sx, std::fma(p[0], cx, 0.0));
        const double w = std::fma(p[1], cx, std::fma(p[0], sx, 0.0));
        xy.push_back(u + (s.x + s.dx));
        xy.push_back(w + (s.y + s.dy));
    }
    return xy;
}

FancyArrow::FancyArrow(const rc::Params& rc, const Shape& s) : Polygon(rc, vertices(s), true), shape_(s) {
    setEdgeDefault(true);  // FancyArrow._edge_default
}

void FancyArrow::setShape(const Shape& s) {
    shape_ = s;
    setXY(vertices(s));
}

Ellipse::Ellipse(const rc::Params& rc, double x, double y, double w, double h, double a, bool circle)
    : Patch(rc), cx(x), cy(y), width(w), height(h), angle(a), isCircle(circle) {}

Path Ellipse::path() const { return unitCirclePath(); }

transforms::TransformPtr Ellipse::patchTransform() const {
    auto t = std::make_shared<transforms::Affine2D>();
    t->scale(width * 0.5, height * 0.5 * 1.0);
    t->rotateDeg(angle);
    t->scale(1, 1 / 1.0);
    t->translate(cx, cy);
    return t;
}

Arc::Arc(const rc::Params& rc, double x, double y, double w, double h, double a, double theta1, double theta2)
    : Ellipse(rc, x, y, w, h, a), theta1_(theta1), theta2_(theta2), stretched_(stretch()),
      path_(Path::arc(stretched_[0], stretched_[1], rc)) {}

Arc::Stretch Arc::stretch() const {
    const auto stretched = [&](double theta, double scale) {
        theta = radiansOf(theta);
        const double degrees = degreesOf(std::atan2(scale * std::sin(theta), std::cos(theta)));
        return modulo(degrees + 360, 360);
    };
    const bool full = theta1_ != theta2_ && modulo(theta1_, 360) == modulo(theta2_, 360);
    if (width != height && !full) return {stretched(theta1_, width / height), stretched(theta2_, width / height), width, height};
    return {theta1_, theta2_, width, height};
}

void Arc::draw(Renderer& renderer) {
    if (!visible) return;
    if (const Stretch now = stretch(); now != stretched_) {  // _update_path
        stretched_ = now;
        path_ = Path::arc(now[0], now[1], rc_);
    }
    const auto corner = transform->transform(stretched_[2], stretched_[3]), origin = transform->transform(0, 0);
    const double pixels = (1.0 / 1.89818e-6) * 0.5;
    if ((corner[0] - origin[0] < pixels && corner[1] - origin[1] < pixels) || !box) return Patch::draw(renderer);

    using Points = std::vector<std::array<double, 2>>;
    const auto lineCircle = [](double x0, double y0, double x1, double y1) -> Points {
        const double dx = x1 - x0, dy = y1 - y0;
        const double dr2 = dx * dx + dy * dy, D = x0 * y1 - x1 * y0;
        const double discrim = dr2 - D * D;
        if (!(discrim >= 0.0)) return {};
        const double sign = std::copysign(1.0, dy), root = std::sqrt(discrim);
        return {{(D * dy + sign * dx * root) / dr2, (-D * dx + std::fabs(dy) * root) / dr2},
                {(D * dy - sign * dx * root) / dr2, (-D * dx - std::fabs(dy) * root) / dr2}};
    };
    // the box's outline where the ellipse is the unit circle
    const Path unit = Path::unitRectangle(rc_);
    const auto toUnit = transforms::subtract(std::make_shared<transforms::BboxTransformTo>(box), fullTransform());
    std::vector<double> v = *unit.vertices;
    for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
        const auto p = toUnit->transform(v[i], v[i + 1]);
        v[i] = p[0], v[i + 1] = p[1];
    }
    const double first = stretched_[0], last = stretched_[1], epsilon = 1e-9;
    std::set<double> thetas;
    for (std::size_t i = 0; i + 3 < v.size(); i += 2) {
        const double x0 = v[i], y0 = v[i + 1], x1 = v[i + 2], y1 = v[i + 3];
        for (const auto& p : lineCircle(x0, y0, x1, y1)) {
            if (!(std::min(x0, x1) - epsilon < p[0] && p[0] < std::max(x0, x1) + epsilon && std::min(y0, y1) - epsilon < p[1] &&
                  p[1] < std::max(y0, y1) + epsilon))
                continue;
            const double theta = modulo(degreesOf(std::atan2(p[1], p[0])) + 360, 360);
            if (first < theta && theta < last) thetas.insert(theta);
        }
    }
    std::vector<double> ends(thetas.begin(), thetas.end());
    ends.push_back(last);
    const Path outline = Path::make(v, unit.codes ? *unit.codes : std::vector<unsigned char>{}, rc_);
    mpl::PathIterator it(outline.vertices, outline.codes, outline.shouldSimplify, outline.simplifyThreshold);
    agg::trans_affine identity;
    bool inside = mpl::point_in_path(std::cos(radiansOf(first)), std::sin(radiansOf(first)), 0.0, it, identity);
    const Path whole = path_;
    double from = first;
    for (double theta : ends) {
        if (inside) {
            path_ = shapes::arc(from, theta, 8, false, rc_);
            Patch::draw(renderer);
        }
        inside = !inside;
        from = theta;
    }
    path_ = whole;
}

Annulus::Annulus(const rc::Params& rc, double x, double y, double a0, double b0, double w, double t)
    : Patch(rc), cx(x), cy(y), a(a0), b(b0), width(w), angle(t) {}

Path Annulus::path() const {
    // an outer ring, then the inner one backwards
    std::vector<double> ring;
    std::vector<unsigned char> codes;
    Path::arcData(0, 360, &ring, &codes);
    const std::size_t n = codes.size();
    const auto placed = [&](double sx, double sy) {
        transforms::Affine2D t;
        t.scale(sx, sy);
        t.rotateDeg(angle);
        t.translate(cx, cy);
        return t.matrix();
    };
    const auto outer = placed(a, b), inner = placed(a - width, b - width);
    std::vector<double> v;
    const auto push = [&](const transforms::Matrix& m, std::size_t i) {
        const auto p = transforms::apply(m, ring[2 * i], ring[2 * i + 1]);
        v.push_back(p[0]), v.push_back(p[1]);
    };
    for (std::size_t i = 0; i < n; ++i) push(outer, i);
    for (std::size_t i = n; i-- > 0;) push(inner, i);
    push(outer, 0);
    v.insert(v.end(), {0, 0});
    std::vector<unsigned char> all = codes;
    all.push_back(MOVETO);
    all.insert(all.end(), codes.begin() + 1, codes.end());
    all.push_back(MOVETO), all.push_back(CLOSEPOLY);
    return Path::make(std::move(v), std::move(all), rc_);
}

}  // namespace calculate_plot::engine
