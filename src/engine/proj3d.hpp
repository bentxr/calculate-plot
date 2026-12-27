// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/proj3d.py and axes3d.py (Axes3D.get_proj, _calc_view_axes).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <array>
#include <vector>

namespace calculate_plot::engine::proj3d {

using Vec3 = std::array<double, 3>;
using Matrix4 = std::array<std::array<double, 4>, 4>;  // by rows

// np.dot of matrices, and of one with points: the sums in the order, and fused as, the reference machine's OpenBLAS makes them. A
// point alone takes another way (dgemv) than several (dgemm), and its last digit may be another.
Matrix4 dot(const Matrix4& a, const Matrix4& b);
Matrix4 inverse(const Matrix4& m);  // by elimination, with the largest pivots; not finite for a singular one

// world_transformation: the ranges of the data to [0, aspect]. `limits`: of x, y and z, each from and to.
Matrix4 world(const std::array<double, 6>& limits, const Vec3& aspect);
// _view_axes: the unit vectors to the right of the screen, to its top and out of it, for an eye at `eye` that looks at `centre`
struct ViewAxes {
    Vec3 u, v, w;
};
ViewAxes viewAxes(const Vec3& eye, const Vec3& centre, const Vec3& vertical, double roll);
Matrix4 viewTransformation(const ViewAxes& axes, const Vec3& eye);
Matrix4 perspective(double front, double back, double focalLength);
Matrix4 orthographic(double front, double back);

// How the box of the axes is seen (view_init, set_proj_type, set_box_aspect)
struct View {
    double elev = 30, azim = -60, roll = 0;  // degrees
    int vertical = 2;                        // the axis that points up: 0, 1, 2
    double focalLength = 1;                  // infinite: orthographic
    double distance = 10;                    // Axes3D._dist
    Vec3 boxAspect{};                        // Axes3D._box_aspect
};
// Axes3D.get_proj, and the axes of the view that it leaves
struct Projection {
    Matrix4 matrix;
    ViewAxes axes;
};
Projection projection(const View& view, const std::array<double, 6>& scaledLimits);

// proj_transform: the points on the screen, with their depth. x, y and z have one size.
std::vector<Vec3> transform(const std::vector<Vec3>& points, const Matrix4& matrix);

double normAngle(double degrees);  // art3d._norm_angle: to (-180, 180]

}  // namespace calculate_plot::engine::proj3d
