// Derived from Matplotlib 3.11.2: lib/matplotlib/colors.py (LightSource, rgb_to_hsv, hsv_to_rgb).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/light_source.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::engine {

namespace {

constexpr double kRadian = 3.141592653589793 / 180;

// np.clip: a NaN stays
double clip01(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

using Rgb = std::array<double, 3>;

Rgb rgbToHsv(const Rgb& c) {
    const double most = std::max({c[0], c[1], c[2]}), delta = most - std::min({c[0], c[1], c[2]});
    Rgb out{0, most > 0 ? delta / most : 0, most};
    if (delta > 0) {  // (the last that is the largest decides)
        if (c[0] == most) out[0] = (c[1] - c[2]) / delta;
        if (c[1] == most) out[0] = 2.0 + (c[2] - c[0]) / delta;
        if (c[2] == most) out[0] = 4.0 + (c[0] - c[1]) / delta;
    }
    double h = std::fmod(out[0] / 6.0, 1.0);  // Python's %: of the sign of 1
    if (h < 0) h += 1.0;
    out[0] = h == 0 ? 0 : h;
    return out;
}

Rgb hsvToRgb(const Rgb& c) {
    const double h = c[0], s = c[1], v = c[2];
    if (s == 0) return {v, v, v};
    const double h6 = h * 6.0;
    const int i = int(h6);
    const double part = h6 - i;
    const double p = v * (1.0 - s), q = v * (1.0 - s * part), t = v * (1.0 - s * (1.0 - part));
    switch (i % 6) {
        case 0: return {v, t, p};
        case 1: return {q, v, p};
        case 2: return {p, v, t};
        case 3: return {p, q, v};
        case 4: return {t, p, v};
        default: return {v, p, q};
    }
}

}  // namespace

std::array<double, 3> LightSource::direction() const {
    const double az = (90 - azdeg) * kRadian, alt = altdeg * kRadian;
    return {std::cos(az) * std::cos(alt), std::sin(az) * std::cos(alt), std::sin(alt)};
}

bool LightSource::hillshade(const ImageArray& elevation, double vertExag, double dx, double dy, double fraction, ImageArray* out,
                            std::string* error) const {
    const int rows = elevation.rows, cols = elevation.cols;
    if (rows < 2 || cols < 2)
        return *error = "Shape of array too small to calculate a numerical gradient, at least (edge_order + 1) elements are required.", false;
    dy = -dy;  // (the rows of an image go down)
    const auto z = [&](int r, int c) { return vertExag * elevation.data[std::size_t(r) * std::size_t(cols) + std::size_t(c)]; };
    ImageArray normals;
    normals.rows = rows, normals.cols = cols, normals.channels = 3;
    normals.data.reserve(std::size_t(rows) * std::size_t(cols) * 3);
    for (int r = 0; r < rows; ++r)
        for (int c = 0; c < cols; ++c) {
            // np.gradient: central differences, one-sided at the edges
            const double alongY = r == 0          ? (z(1, c) - z(0, c)) / dy
                                  : r == rows - 1 ? (z(r, c) - z(r - 1, c)) / dy
                                                  : (z(r + 1, c) - z(r - 1, c)) / (2.0 * dy);
            const double alongX = c == 0          ? (z(r, 1) - z(r, 0)) / dx
                                  : c == cols - 1 ? (z(r, c) - z(r, c - 1)) / dx
                                                  : (z(r, c + 1) - z(r, c - 1)) / (2.0 * dx);
            const double x = -alongX, y = -alongY, length = std::sqrt(x * x + y * y + 1.0);
            normals.data.push_back(x / length), normals.data.push_back(y / length), normals.data.push_back(1 / length);
        }
    *out = shadeNormals(normals, fraction);
    return true;
}

ImageArray LightSource::shadeNormals(const ImageArray& normals, double fraction) const {
    const std::array<double, 3> d = direction();
    ImageArray out;
    out.rows = normals.rows, out.cols = normals.cols;
    bool nan = false;
    double least = HUGE_VAL, most = -HUGE_VAL;
    for (std::size_t i = 0; i + 2 < normals.data.size(); i += 3) {
        // ndarray.dot of three values: one by one, not fused
        const double v = normals.data[i] * d[0] + normals.data[i + 1] * d[1] + normals.data[i + 2] * d[2];
        nan = nan || std::isnan(v);
        least = std::min(least, v), most = std::max(most, v);
        out.data.push_back(v);
    }
    // the contrast exaggerated, then the range taken to 0 to 1 unless all is lit alike (or a NaN is the least)
    const bool stretch = !nan && most - least > 1e-6;
    for (double& v : out.data) {
        v *= fraction;
        if (stretch) v = (v - least) / (most - least);
        v = clip01(v);
    }
    return out;
}

bool LightSource::blend(const std::string& mode, const ImageArray& rgb, const ImageArray& intensity, const Saturation& hsv, ImageArray* out,
                        std::string* error) {
    const bool single = rgb.dtype == colors::DType::Float32;  // (the light is float64: only what is of the colours alone is rounded)
    const auto f = [&](double v) { return single ? double(float(v)) : v; };
    if (single && mode == "hsv") return *error = "Cannot cast array data from dtype('float64') to dtype('float32') according to the rule 'safe'", false;
    const auto channels = std::size_t(rgb.channels);
    ImageArray made;
    made.rows = rgb.rows, made.cols = rgb.cols, made.channels = mode == "hsv" ? 3 : rgb.channels;
    for (std::size_t i = 0; i < intensity.data.size(); ++i) {
        const double light = intensity.data[i];
        const double* c = &rgb.data[i * channels];
        if (mode != "hsv") {
            for (std::size_t k = 0; k < channels; ++k) {
                const double v = c[k];
                if (mode == "soft") made.data.push_back(2 * light * v + (1 - 2 * light) * f(v * v));  // "pegtop"
                else made.data.push_back(v <= 0.5 ? 2 * light * v : 1 - 2 * (1 - light) * f(1 - v));
            }
            continue;
        }
        for (std::size_t k = 0; k < 3; ++k)
            if (!(c[k] >= 0 && c[k] <= 1)) return *error = "Input array must be in the range [0, 1].", false;
        const double at = 2 * light - 1;  // -1 to 1
        Rgb own = rgbToHsv({c[0], c[1], c[2]});
        double &sat = own[1], &val = own[2];
        if (std::fabs(sat) > 1e-10 && at > 0) sat = (1 - at) * sat + at * hsv.maxSat;
        else if (std::fabs(sat) > 1e-10 && at < 0) sat = (1 + at) * sat - at * hsv.minSat;
        if (at > 0) val = (1 - at) * val + at * hsv.maxVal;
        else if (at < 0) val = (1 + at) * val - at * hsv.minVal;
        sat = clip01(sat), val = clip01(val);
        for (const double v : hsvToRgb(own)) made.data.push_back(v);
    }
    *out = std::move(made);
    return true;
}

}  // namespace calculate_plot::engine
