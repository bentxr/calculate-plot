// numpy.polyfit: the least squares of the powers of x, each divided by its norm, without the directions whose singular value is
// less than the number of points times the precision of a number. NumPy asks LAPACK's dgelsd for them; here they are the singular
// values of R of a QR decomposition (Householder), by Jacobi's rotations. The coefficients are the same but for rounding.
#include "tables/fit.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::tables {

namespace {

constexpr std::size_t kCurve = 200;  // the points of the curve
constexpr double kPrecision = std::numeric_limits<double>::epsilon();

using Columns = std::vector<std::vector<double>>;

double dot(const std::vector<double>& a, const std::vector<double>& b, std::size_t from = 0) {
    double sum = 0;
    for (std::size_t i = from; i < a.size(); ++i) sum += a[i] * b[i];
    return sum;
}

// a becomes R (above its diagonal, with it) and b becomes Q^T b, in their first rows
void decompose(Columns* a, std::vector<double>* b) {
    const std::size_t rows = b->size();
    for (std::size_t k = 0; k < a->size() && k < rows; ++k) {
        std::vector<double>& v = (*a)[k];
        const double norm = std::sqrt(dot(v, v, k));
        if (norm == 0) continue;
        const double diagonal = v[k] > 0 ? -norm : norm;
        v[k] -= diagonal;
        const double half = dot(v, v, k) / 2;
        const auto reflect = [&](std::vector<double>* of) {
            const double f = dot(v, *of, k) / half;
            for (std::size_t i = k; i < rows; ++i) (*of)[i] -= f * v[i];
        };
        for (std::size_t j = k + 1; j < a->size(); ++j) reflect(&(*a)[j]);
        reflect(b);
        v[k] = diagonal;
        std::fill(v.begin() + std::ptrdiff_t(k) + 1, v.end(), 0.0);
    }
}

// The shortest solution of the square system a x = b without the directions of small singular values, whose number is less than
// the columns' in *rank
std::vector<double> solve(Columns a, const std::vector<double>& b, double least, std::size_t* rank) {
    const std::size_t n = a.size();
    Columns v(n, std::vector<double>(n));
    for (std::size_t i = 0; i < n; ++i) v[i][i] = 1;
    for (int sweep = 0, turned = 1; turned && sweep < 60; ++sweep) {
        turned = 0;
        for (std::size_t p = 0; p < n; ++p)
            for (std::size_t q = p + 1; q < n; ++q) {
                const double pp = dot(a[p], a[p]), qq = dot(a[q], a[q]), pq = dot(a[p], a[q]);
                if (std::abs(pq) <= kPrecision * std::sqrt(pp) * std::sqrt(qq)) continue;
                turned = 1;
                const double z = (qq - pp) / (2 * pq), t = (z < 0 ? -1 : 1) / (std::abs(z) + std::sqrt(1 + z * z)), c = 1 / std::sqrt(1 + t * t), s = c * t;
                for (Columns* m : {&a, &v})
                    for (std::size_t i = 0; i < n; ++i) {
                        const double x = (*m)[p][i], y = (*m)[q][i];
                        (*m)[p][i] = c * x - s * y, (*m)[q][i] = s * x + c * y;
                    }
            }
    }
    double largest = 0;
    for (const auto& column : a) largest = std::max(largest, std::sqrt(dot(column, column)));
    std::vector<double> out(n);
    *rank = 0;
    for (std::size_t k = 0; k < n; ++k) {
        const double square = dot(a[k], a[k]);
        if (std::sqrt(square) <= least * largest) continue;
        ++*rank;
        const double f = dot(a[k], b) / square;
        for (std::size_t i = 0; i < n; ++i) out[i] += f * v[k][i];
    }
    return out;
}

}  // namespace

double polynomialAt(const std::vector<double>& coefficients, double x) {
    double y = 0;
    for (const double c : coefficients) y = y * x + c;
    return y;
}

std::optional<PolynomialFit> fitPolynomial(const std::vector<double>& xs, const std::vector<double>& ys, int degree, std::string* error) {
    if (degree < 0 || degree > kHighestDegree) return *error = "the degree of a fit goes from 0 to " + std::to_string(kHighestDegree), std::nullopt;
    if (xs.size() != ys.size()) return *error = "a fit needs as many x as y, not " + std::to_string(xs.size()) + " and " + std::to_string(ys.size()), std::nullopt;
    std::vector<double> x, y;
    for (std::size_t i = 0; i < xs.size(); ++i)
        if (std::isfinite(xs[i]) && std::isfinite(ys[i])) x.push_back(xs[i]), y.push_back(ys[i]);
    if (x.empty()) return *error = "there is no point to fit", std::nullopt;
    const std::size_t terms = std::size_t(degree) + 1, rows = std::max(x.size(), terms);  // (with rows of zeros when the points are fewer)
    Columns powers(terms, std::vector<double>(rows));
    std::vector<double> norms(terms);
    std::vector<double> power(x.size(), 1.0);
    for (std::size_t k = terms; k-- > 0;) {
        norms[k] = std::sqrt(dot(power, power));
        if (!std::isfinite(norms[k]) || norms[k] == 0) return *error = "the powers of x that the fit needs are " + std::string(norms[k] == 0 ? "all 0" : "too large"), std::nullopt;
        for (std::size_t i = 0; i < x.size(); ++i) powers[k][i] = power[i] / norms[k], power[i] *= x[i];
    }
    PolynomialFit fit;
    fit.points = x.size();
    std::vector<double> b = y;
    b.resize(rows);
    decompose(&powers, &b);
    for (auto& column : powers) column.resize(terms);
    b.resize(terms);
    std::size_t rank = 0;
    fit.coefficients = solve(std::move(powers), b, double(x.size()) * kPrecision, &rank);
    fit.poorlyConditioned = rank < terms;
    for (std::size_t k = 0; k < terms; ++k) {
        fit.coefficients[k] /= norms[k];
        if (!std::isfinite(fit.coefficients[k])) return *error = "the values are too large to be fitted", std::nullopt;
    }
    double squares = 0;
    for (std::size_t i = 0; i < x.size(); ++i) {
        const double off = y[i] - polynomialAt(fit.coefficients, x[i]);
        squares += off * off;
    }
    fit.deviation = std::sqrt(squares / double(x.size()));
    fit.from = *std::min_element(x.begin(), x.end()), fit.to = *std::max_element(x.begin(), x.end());
    return fit;
}

Curve curveOf(const PolynomialFit& fit) {
    Curve out;
    const double width = fit.to - fit.from, step = width / double(kCurve - 1);
    for (std::size_t i = 0; i < kCurve; ++i) {
        const double at = step == 0 ? double(i) / double(kCurve - 1) * width : double(i) * step;
        out.x.push_back(i + 1 == kCurve ? fit.to : at + fit.from);
        out.y.push_back(polynomialAt(fit.coefficients, out.x.back()));
    }
    return out;
}

}  // namespace calculate_plot::tables
