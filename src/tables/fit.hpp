#pragma once
// The polynomial that numpy.polyfit fits to points.

#include "calculate-plot/tables.hpp"

#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::tables {

constexpr int kHighestDegree = 20;
// Over the points whose x and y are both finite numbers. Nothing, with the reason in *error, when there is none.
std::optional<PolynomialFit> fitPolynomial(const std::vector<double>& x, const std::vector<double>& y, int degree, std::string* error);
// numpy.polyval
double polynomialAt(const std::vector<double>& coefficients, double x);
// The curve of a fit: its places from the least x to the largest, as numpy.linspace gives them, and its values there
struct Curve {
    std::vector<double> x, y;
};
Curve curveOf(const PolynomialFit& fit);

}  // namespace calculate_plot::tables
