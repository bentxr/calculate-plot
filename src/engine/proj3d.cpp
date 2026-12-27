// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/proj3d.py, axes3d.py (Axes3D.get_proj, _calc_view_axes,
// _roll_to_vertical) and art3d.py (_norm_angle).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/proj3d.hpp"

#include <cmath>
#include <utility>

namespace calculate_plot::engine::proj3d {

namespace {

constexpr double kPi = 3.14159265358979323846;

double degrees(double d) { return d * (kPi / 180.0); }  // np.deg2rad

double norm(const Vec3& v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }  // np.linalg.norm

Vec3 cross(const Vec3& a, const Vec3& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }

Vec3 over(const Vec3& v, double d) { return {v[0] / d, v[1] / d, v[2] / d}; }

// np.dot of a 3 x 3 matrix by rows with a vector (OpenBLAS dgemv_t, what is left of its blocks of four)
Vec3 dot(const std::array<Vec3, 3>& m, const Vec3& v) {
    Vec3 out{};
    for (std::size_t i = 0; i < 3; ++i) out[i] = std::fma(m[i][2], v[2], std::fma(m[i][0], v[0], m[i][1] * v[1]));
    return out;
}

// _rotation_about_vector
std::array<Vec3, 3> rotation(const Vec3& about, double angle) {
    const auto [x, y, z] = over(about, norm(about));
    const double s = std::sin(angle), c = std::cos(angle), half = std::sin(angle / 2), t = 2 * (half * half);
    return {{{t * x * x + c, t * x * y - z * s, t * x * z + y * s}, {t * y * x + z * s, t * y * y + c, t * y * z - x * s}, {t * z * x - y * s, t * z * y + x * s, t * z * z + c}}};
}

// _roll_to_vertical (np.roll)
Vec3 rolled(const Vec3& v, int vertical) {
    Vec3 out{};
    for (int i = 0; i < 3; ++i) out[std::size_t((i + vertical - 2 + 3) % 3)] = v[std::size_t(i)];
    return out;
}

}  // namespace

Matrix4 dot(const Matrix4& a, const Matrix4& b) {
    Matrix4 out{};
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j)
            for (std::size_t k = 0; k < 4; ++k) out[i][j] = std::fma(a[i][k], b[k][j], out[i][j]);
    return out;
}

Matrix4 inverse(const Matrix4& given) {
    // LAPACK's dgesv as OpenBLAS does it: the two triangles column by column, each number less the sum of its products (above the
    // diagonal, from the last), with the largest pivots; then each column of the identity through them. The divisions by the diagonal
    // are products with its reciprocals.
    Matrix4 m = given, out{};
    for (std::size_t i = 0; i < 4; ++i) out[i][i] = 1;
    for (std::size_t c = 0; c < 4; ++c) {
        for (std::size_t r = 0; r < 4; ++r) {
            double sum = 0;
            if (r < c)
                for (std::size_t k = r; k-- > 0;) sum += m[r][k] * m[k][c];
            else
                for (std::size_t k = 0; k < c; ++k) sum += m[r][k] * m[k][c];
            m[r][c] -= sum;
        }
        std::size_t pivot = c;
        for (std::size_t r = c + 1; r < 4; ++r)
            if (std::abs(m[r][c]) > std::abs(m[pivot][c])) pivot = r;
        std::swap(m[c], m[pivot]), std::swap(out[c], out[pivot]);
        for (std::size_t r = c + 1; r < 4; ++r) m[r][c] *= 1 / m[c][c];
    }
    for (std::size_t k = 0; k < 4; ++k) {
        for (std::size_t c = 0; c < 4; ++c)
            for (std::size_t r = c + 1; r < 4; ++r) out[r][k] -= m[r][c] * out[c][k];
        for (std::size_t c = 4; c-- > 0;) {
            out[c][k] *= 1 / m[c][c];
            for (std::size_t r = 0; r < c; ++r) out[r][k] -= m[r][c] * out[c][k];
        }
    }
    return out;
}

Matrix4 world(const std::array<double, 6>& l, const Vec3& aspect) {
    const double dx = (l[1] - l[0]) / aspect[0], dy = (l[3] - l[2]) / aspect[1], dz = (l[5] - l[4]) / aspect[2];
    return {{{1 / dx, 0, 0, -l[0] / dx}, {0, 1 / dy, 0, -l[2] / dy}, {0, 0, 1 / dz, -l[4] / dz}, {0, 0, 0, 1}}};
}

ViewAxes viewAxes(const Vec3& eye, const Vec3& centre, const Vec3& vertical, double roll) {
    Vec3 w{eye[0] - centre[0], eye[1] - centre[1], eye[2] - centre[2]};
    w = over(w, norm(w));
    Vec3 u = cross(vertical, w);
    u = over(u, norm(u));
    Vec3 v = cross(w, u);
    if (roll != 0) {  // (a turn of the camera is the contrary one of the world)
        const auto turn = rotation(w, -roll);
        u = dot(turn, u);
        v = dot(turn, v);
    }
    return {u, v, w};
}

Matrix4 viewTransformation(const ViewAxes& a, const Vec3& eye) {
    const Matrix4 turn{{{a.u[0], a.u[1], a.u[2], 0}, {a.v[0], a.v[1], a.v[2], 0}, {a.w[0], a.w[1], a.w[2], 0}, {0, 0, 0, 1}}};
    const Matrix4 move{{{1, 0, 0, -eye[0]}, {0, 1, 0, -eye[1]}, {0, 0, 1, -eye[2]}, {0, 0, 0, 1}}};
    return dot(turn, move);
}

Matrix4 perspective(double front, double back, double focalLength) {
    const double b = (front + back) / (front - back), c = -2 * (front * back) / (front - back);
    return {{{focalLength, 0, 0, 0}, {0, focalLength, 0, 0}, {0, 0, b, c}, {0, 0, -1, 0}}};
}

Matrix4 orthographic(double front, double back) { return {{{2, 0, 0, 0}, {0, 2, 0, 0}, {0, 0, -2, 0}, {0, 0, -(front + back), -(front - back)}}}; }

double normAngle(double a) {
    a = std::fmod(a + 360, 360);  // (Python's %, of the sign of 360)
    if (a < 0) a += 360;
    return a > 180 ? a - 360 : a;
}

Projection projection(const View& view, const std::array<double, 6>& limits) {
    const Vec3 aspect = rolled(view.boxAspect, view.vertical);
    const Matrix4 toWorld = world(limits, aspect);
    const Vec3 centre{0.5 * aspect[0], 0.5 * aspect[1], 0.5 * aspect[2]};
    const double elev = degrees(view.elev), azim = degrees(view.azim);
    const Vec3 from = rolled({std::cos(elev) * std::cos(azim), std::cos(elev) * std::sin(azim), std::sin(elev)}, view.vertical);
    Vec3 eye{};
    for (std::size_t i = 0; i < 3; ++i) eye[i] = centre[i] + view.distance * from[i];
    Vec3 up{};
    up[std::size_t(view.vertical)] = std::abs(degrees(normAngle(view.elev))) > kPi / 2 ? -1 : 1;
    Projection out{{}, viewAxes(eye, centre, up, degrees(normAngle(view.roll)))};
    Matrix4 project;
    if (std::isinf(view.focalLength)) {
        project = orthographic(-view.distance, view.distance);
    } else {  // (the eye goes back as the focal length grows, so that the box keeps its size)
        for (std::size_t i = 0; i < 3; ++i) eye[i] = centre[i] + view.distance * from[i] * view.focalLength;
        project = perspective(-view.distance, view.distance, view.focalLength);
    }
    out.matrix = dot(project, dot(viewTransformation(out.axes, eye), toWorld));
    return out;
}

std::vector<Vec3> transform(const std::vector<Vec3>& points, const Matrix4& m) {
    std::vector<Vec3> out(points.size());
    for (std::size_t n = 0; n < points.size(); ++n) {
        const auto [x, y, z] = points[n];
        std::array<double, 4> r{};
        for (std::size_t i = 0; i < 4; ++i)
            r[i] = points.size() == 1 ? (m[i][0] * x + m[i][2] * z) + (m[i][1] * y + m[i][3]) : std::fma(m[i][3], 1.0, std::fma(m[i][2], z, std::fma(m[i][1], y, m[i][0] * x)));
        out[n] = {r[0] / r[3], r[1] / r[3], r[2] / r[3]};
    }
    return out;
}

}  // namespace calculate_plot::engine::proj3d
