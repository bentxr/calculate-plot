// Derived from Matplotlib 3.11.2: lib/matplotlib/colors.py (MultivarColormap, BivarColormap, SegmentedBivarColormap,
// BivarColormapFromImage) and lib/matplotlib/_cm_multivar.py, _cm_bivar.py (the registered ones).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "colors/multivariate.hpp"

#include "support/embedded.hpp"
#include "support/histogram.hpp"
#include "support/json.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::colors {

namespace {

bool isBad(const MaskedArray& x, bool anyMasked, std::size_t i) { return anyMasked ? x.masked(i) : std::isnan(x.data[i]); }
bool isMasked(const MaskedArray& x) {
    return std::any_of(x.mask.begin(), x.mask.end(), [](bool b) { return b; });
}

const support::Json& registered() {
    static const support::Json doc = [] {
        auto parsed = support::parseJson(embedded::file("data/colormaps.json"), nullptr);
        return parsed ? *parsed : support::Json();
    }();
    return doc;
}

}  // namespace

std::optional<MultivarColormap> MultivarColormap::named(const std::string& name) {
    const support::Json* all = registered().find("multivariate");
    const support::Json* one = all ? all->find(name) : nullptr;
    if (!one) return std::nullopt;
    MultivarColormap out;
    out.subtract = one->find("mode")->asString() == "sRGB_sub";
    for (const support::Json& part : one->find("parts")->items()) {
        std::vector<Rgba> colors;
        for (const support::Json& c : part.items()) colors.push_back({c[0].asNumber(), c[1].asNumber(), c[2].asNumber(), 1});
        Colormap map;
        std::string unused;
        Colormap::fromList(name + std::to_string(out.parts.size()), colors, std::nullopt, 256, 1, &map, &unused);
        out.parts.push_back(std::move(map));
    }
    return out;
}

bool MultivarColormap::operator()(const std::vector<MaskedArray>& x, std::optional<double> alpha, bool bytes, bool clip, std::vector<Rgba>* out,
                                  std::string* error) const {
    if (x.size() != parts.size())
        return *error = "For the selected colormap the data must have a first dimension " + std::to_string(parts.size()) + ", not " + std::to_string(x.size()), false;
    if (bytes && !clip) return *error = "clip cannot be false while bytes is true as uint8 does not support values below 0 or above 255.", false;
    out->clear();
    for (std::size_t k = 0; k < parts.size(); ++k) {
        std::vector<Rgba> own;
        if (!parts[k](x[k], nullptr, false, &own, error)) return false;
        if (k == 0) {
            *out = std::move(own);
            continue;
        }
        for (std::size_t i = 0; i < own.size(); ++i) {
            for (std::size_t c = 0; c < 3; ++c) (*out)[i][c] += own[i][c];
            (*out)[i][3] *= own[i][3];
        }
    }
    std::vector<bool> masked;
    for (const MaskedArray& a : x) masked.push_back(isMasked(a));
    for (std::size_t i = 0; i < out->size(); ++i) {
        Rgba& c = (*out)[i];
        for (std::size_t j = 0; subtract && j < 3; ++j) c[j] -= double(parts.size() - 1);
        for (std::size_t k = 0; k < x.size(); ++k)
            if (isBad(x[k], masked[k], i)) c = bad;
        if (clip)
            for (double& v : c) v = std::clamp(v, 0.0, 1.0);
        if (alpha) c[3] *= clip ? std::clamp(*alpha, 0.0, 1.0) : *alpha;
        if (bytes)
            for (double& v : c) v = std::trunc(v * 255);
    }
    return true;
}

std::optional<BivarColormap> BivarColormap::named(const std::string& name) {
    const support::Json* all = registered().find("bivariate");
    const support::Json* one = all ? all->find(name) : nullptr;
    if (!one) return std::nullopt;
    const support::Json& rows = *registered().find("bivariate_patches")->find(one->find("patch")->asString());
    std::vector<std::array<double, 3>> patch;
    for (const support::Json& row : rows.items())
        for (const support::Json& c : row.items()) patch.push_back({c[0].asNumber(), c[1].asNumber(), c[2].asNumber()});
    BivarColormap out = segmented(patch, (long long)rows.size(), (long long)rows[0].size(), 256);
    out.name = name;
    out.shape = one->find("shape")->asString();
    out.origin = {(*one->find("origin"))[0].asNumber(), (*one->find("origin"))[1].asNumber()};
    return out;
}

BivarColormap BivarColormap::segmented(const std::vector<std::array<double, 3>>& patch, long long rows, long long cols, long long size) {
    BivarColormap out;
    out.n = out.m = size;
    const std::vector<double> row = support::npLinspace(0, double(rows - 1), size), col = support::npLinspace(0, double(cols - 1), size);
    const auto at = [&](long long r, long long c) -> const std::array<double, 3>& { return patch[std::size_t(r * cols + c)]; };
    out.lut.reserve(std::size_t(size * size));
    for (const double r : row)
        for (const double c : col) {
            const auto left = (long long)r, top = (long long)c;
            const double rf = r - double(left), cf = c - double(top);
            const long long right = std::min(left + 1, rows - 1), bottom = std::min(top + 1, cols - 1);
            Rgba made{0, 0, 0, 1};
            for (std::size_t k = 0; k < 3; ++k)
                made[k] = at(left, top)[k] * (1 - rf) * (1 - cf) + at(right, top)[k] * rf * (1 - cf) + at(left, bottom)[k] * (1 - rf) * cf +
                          at(right, bottom)[k] * rf * cf;
            out.lut.push_back(made);
        }
    return out;
}

bool BivarColormap::operator()(const MaskedArray& x0, const MaskedArray& x1, std::optional<double> alpha, bool bytes, std::vector<Rgba>* out,
                               std::string* error) const {
    const bool circle = shape == "circle" || shape == "circleignore", drop = shape == "ignore" || shape == "circleignore";
    const bool floats[2] = {isFloat(x0.dtype), isFloat(x1.dtype)};
    if (circle && !(floats[0] && floats[1])) return *error = "Circular bivariate colormaps are only implemented for use with with floats", false;
    const bool singles[2] = {x0.dtype == DType::Float32, x1.dtype == DType::Float32};
    const bool both = singles[0] && singles[1];
    const auto f = [](double v, bool s) { return s ? double(float(v)) : v; };
    const long long sizes[2] = {n, m};
    const bool masked[2] = {isMasked(x0), isMasked(x1)};
    const auto stored = [&](const Rgba& c) {
        Rgba r = c;
        for (double& v : r) v = f(v, single);
        return r;
    };
    const bool badIsZero = bad == Rgba{0, 0, 0, 0};
    out->clear();
    for (std::size_t i = 0; i < x0.data.size(); ++i) {
        const bool isbad = isBad(x0, masked[0], i) || isBad(x1, masked[1], i);
        double x[2] = {x0.data[i], x1.data[i]};
        if (circle) {
            const double a = f(x[0] - 0.5, singles[0]), b = f(x[1] - 0.5, singles[1]);
            const double radii = f(f(a * a, singles[0]) + f(b * b, singles[1]), both);
            if (radii > 0.25 && drop) x[0] = x[1] = -1;
            if (radii > 0.25 && !drop) {
                const double over = f(2 * f(std::sqrt(radii), both), both);
                x[0] = f(f(f(x[0] - 0.5, singles[0]) / over, both) + 0.5, both), x[1] = f(f(f(x[1] - 0.5, singles[1]) / over, both) + 0.5, both);
                x[0] = f(x[0], singles[0]), x[1] = f(x[1], singles[1]);
            }
        }
        long long index[2] = {0, 0};
        bool out_ = false;
        for (int k = 0; k < 2; ++k) {
            const double size = double(sizes[k]);
            if (!circle) {
                const bool above = floats[k] ? x[k] > 1 : x[k] >= size;
                if (x[k] < 0) x[k] = drop ? -1 : 0;
                else if (above) x[k] = drop ? -1 : floats[k] ? 1 : size - 1;
            }
            if (floats[k]) {
                x[k] = f(x[k] * size, singles[k]);
                if (x[k] == size) x[k] = size - 1;
            }
            out_ = out_ || x[k] < 0 || x[k] >= size;
            index[k] = std::isfinite(x[k]) && x[k] >= 0 && x[k] < size ? (long long)x[k] : 0;
        }
        if (out_ || isbad) index[0] = index[1] = 0;
        Rgba c = lut[std::size_t(index[0] * m + index[1])];
        if (out_) c = stored(outside);
        if (isbad) c = stored(bad);
        if (bytes)
            for (double& v : c) v = std::trunc(f(v * 255, single));
        if (alpha) {
            const double a = std::clamp(*alpha, 0.0, 1.0);
            c[3] = bytes ? std::trunc(a * 255) : f(a, single);
            if (badIsZero && isbad) c = {0, 0, 0, 0};
        }
        out->push_back(c);
    }
    return true;
}

bool BivarColormap::resampled(std::array<long long, 2> size, bool transposed, BivarColormap* out, std::string* error) const {
    bool inverted[2];
    const long long own[2] = {n, m};
    for (std::size_t k = 0; k < 2; ++k) {
        inverted[k] = size[k] < 0;
        size[k] = std::abs(size[k]);
        if (size[k] <= 1) size[k] = own[k];
    }
    MaskedArray x[2];
    const auto along = [&](std::size_t k, long long i) {  // np.mgrid[0:1:n*1j]
        if (inverted[k]) i = size[k] - 1 - i;
        return size[k] == 1 ? 0 : double(i) * (1.0 / double(size[k] - 1));
    };
    for (long long i = 0; i < size[0]; ++i)
        for (long long j = 0; j < size[1]; ++j) x[0].data.push_back(along(0, i)), x[1].data.push_back(along(1, j));
    BivarColormap square = *this;
    square.shape = "square";
    BivarColormap made = *this;
    if (!square(x[transposed ? 1 : 0], x[transposed ? 0 : 1], std::nullopt, false, &made.lut, error)) return false;
    made.n = size[0], made.m = size[1];
    if (transposed) std::swap(made.origin[0], made.origin[1]);
    *out = std::move(made);
    return true;
}

Colormap BivarColormap::slice(int variable) const {
    const long long other = variable == 0 ? m : n;
    const long long at = std::min((long long)(origin[std::size_t(1 - variable)] * double(other)), other - 1);
    std::vector<Rgba> row;
    for (long long i = 0; i < (variable == 0 ? n : m); ++i) row.push_back(lut[std::size_t(variable == 0 ? i * m + at : at * m + i)]);
    std::optional<Rgba> ends;
    if (shape == "ignore" || shape == "circleignore") ends = outside;
    return Colormap::listed(row, name + "_" + std::to_string(variable), ends, ends, bad);
}

}  // namespace calculate_plot::colors
