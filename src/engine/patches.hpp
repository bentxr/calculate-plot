// Derived from Matplotlib 3.11.2: lib/matplotlib/patches.py (Patch, RegularPolygon, CirclePolygon, Arrow,
// FancyArrow, Ellipse, Circle, Arc, Annulus), lib/matplotlib/path.py (the unit shapes of Path).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/artist.hpp"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

// The shapes the classmethods of matplotlib.path.Path make
namespace shapes {
Path regularPolygon(int vertices, const rc::Params& rc);                     // Path.unit_regular_polygon
Path regularStar(int vertices, double innerCircle, const rc::Params& rc);  // Path.unit_regular_star
Path circle(double cx, double cy, double radius, const rc::Params& rc);     // Path.circle
Path circleRightHalf(const rc::Params& rc);                                   // Path.unit_circle_righthalf
// Path.arc(theta1, theta2, n) and Path.wedge (closed through the centre); n none: as many as the angle needs
Path arc(double theta1, double theta2, std::optional<int> n, bool wedge, const rc::Params& rc);
}  // namespace shapes

// patches.Patch itself: a look without a shape, for the handles of a legend; drawing it is an error
class PlainPatch : public Patch {
public:
    using Patch::Patch;
    Path path() const override;
};

// A patch whose path is asked for each time (inset_locator.BboxPatch and BboxConnector: they follow the boxes of two Axes)
class FollowingPatch : public Patch {
public:
    FollowingPatch(const rc::Params& rc, std::function<Path()> shape) : Patch(rc), shape_(std::move(shape)) {}
    Path path() const override { return shape_(); }

private:
    std::function<Path()> shape_;
};

// patches.RegularPolygon (and CirclePolygon: one of `resolution` corners)
class RegularPolygon : public Patch {
public:
    RegularPolygon(const rc::Params& rc, double cx, double cy, int vertices, double radius, double orientation);
    Path path() const override { return path_; }
    transforms::TransformPtr patchTransform() const override;

private:
    double cx_, cy_, radius_, orientation_;
    Path path_;
};

// patches.Arrow: a filled arrow from (x, y), of the length of (dx, dy)
class Arrow : public Patch {
public:
    Arrow(const rc::Params& rc, double x, double y, double dx, double dy, double width);
    Path path() const override { return path_; }
    transforms::TransformPtr patchTransform() const override;
    double x, y, dx, dy, width;

private:
    Path path_;
};

// patches.FancyArrow: a polygon of the outline of an arrow, with a head (Axes.arrow)
class FancyArrow : public Polygon {
public:
    struct Shape {
        double x = 0, y = 0, dx = 0, dy = 0, width = 0.001, overhang = 0;
        std::optional<double> headWidth, headLength;
        bool includesHead = false, startsAtZero = false;
        std::string half = "full";  // (shape: 'full', 'left' or 'right')
    };
    FancyArrow(const rc::Params& rc, const Shape& s);
    void setShape(const Shape& s);  // set_data
    const Shape& shape() const { return shape_; }

private:
    static std::vector<double> vertices(const Shape& s);  // _make_verts
    Shape shape_;
};

// patches.Ellipse (and Circle: `isCircle`, one whose width and height are both twice a radius)
class Ellipse : public Patch {
public:
    Ellipse(const rc::Params& rc, double cx, double cy, double width, double height, double angle, bool isCircle = false);
    Path path() const override;
    transforms::TransformPtr patchTransform() const override;
    double cx, cy, width, height, angle;
    const bool isCircle;
};

// patches.Arc: a stretch of an ellipse, not filled. When it is so large that eight curves are not exact enough,
// only the parts inside the Axes (or the figure) are drawn, each by its own eight.
class Arc : public Ellipse {
public:
    Arc(const rc::Params& rc, double cx, double cy, double width, double height, double angle, double theta1, double theta2);
    Path path() const override { return path_; }
    void draw(Renderer& renderer) override;
    transforms::BboxPtr box;  // the Axes' or the figure's, set where it is added

private:
    using Stretch = std::array<double, 4>;
    Stretch stretch() const;  // _theta_stretch: the angles on the unit circle, the width and the height
    double theta1_, theta2_;
    Stretch stretched_;
    Path path_;
};

// patches.Annulus: a ring, circular or elliptical
class Annulus : public Patch {
public:
    Annulus(const rc::Params& rc, double cx, double cy, double a, double b, double width, double angle);
    Path path() const override;
    double cx, cy, a, b, width, angle;
};

}  // namespace calculate_plot::engine
