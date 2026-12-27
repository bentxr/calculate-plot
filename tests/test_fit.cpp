// The polynomials that are fitted to points: what numpy.polyfit gives (tools/oracle/make_fit_oracle.py), but for rounding.
#include "support/json.hpp"
#include "tables/fit.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>
#include <sstream>

using namespace calculate_plot;
using support::Json;

namespace {

std::vector<double> numbers(const Json& list) {
    std::vector<double> out;
    for (const Json& v : list.items()) out.push_back(std::strtod(v.asString().c_str(), nullptr));
    return out;
}
double largest(const std::vector<double>& of) {
    double out = 0;
    for (const double v : of) out = std::max(out, std::abs(v));
    return out;
}

}  // namespace

TEST(Fit, WhatNumPyFits) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/fit.json");
    std::stringstream text;
    text << in.rdbuf();
    support::JsonError wrong;
    const auto cases = support::parseJson(text.str(), &wrong);
    ASSERT_TRUE(cases);
    ASSERT_EQ(cases->items().size(), 14u);
    for (const Json& one : cases->items()) {
        SCOPED_TRACE(one.find("name")->asString());
        const std::vector<double> x = numbers(*one.find("x")), y = numbers(*one.find("y")), coefficients = numbers(*one.find("coefficients"));
        std::string error;
        const auto fit = tables::fitPolynomial(x, y, int(one.find("degree")->asNumber()), &error);
        ASSERT_TRUE(fit) << error;
        EXPECT_EQ(fit->points, x.size());
        EXPECT_EQ(fit->poorlyConditioned, one.find("poor")->asBool());
        ASSERT_EQ(fit->coefficients.size(), coefficients.size());
        const tables::Curve curve = tables::curveOf(*fit);
        EXPECT_EQ(curve.x, numbers(*one.find("places")));
        const std::vector<double> values = numbers(*one.find("values"));
        ASSERT_EQ(curve.y.size(), values.size());
        // (the curves, which are what is drawn: far closer than a hundredth of a pixel. Of large terms that cancel each other, as those of
        // dates, NumPy's values have an error themselves.)
        double terms = 0;
        for (const double c : coefficients) terms = terms * largest(x) + std::abs(c);
        const double near = 1e-9 * largest(values) + 1e-14 * terms;
        for (std::size_t i = 0; i < values.size(); ++i) EXPECT_NEAR(curve.y[i], values[i], near) << i;
        EXPECT_NEAR(fit->deviation, std::strtod(one.find("deviation")->asString().c_str(), nullptr), near);
        // (when they are not told apart by the last digits of the places)
        for (std::size_t k = 0; one.find("well")->asBool() && k < coefficients.size(); ++k) EXPECT_NEAR(fit->coefficients[k], coefficients[k], 1e-7 * std::abs(coefficients[k])) << k;
    }
}

TEST(Fit, OnlyPointsWithBothNumbers) {
    const double none = std::numeric_limits<double>::quiet_NaN(), infinite = std::numeric_limits<double>::infinity();
    std::string error;
    const auto fit = tables::fitPolynomial({0, 1, none, 2, 3, infinite}, {1, 3, 7, none, 7, 2}, 1, &error);
    ASSERT_TRUE(fit) << error;
    EXPECT_EQ(fit->points, 3u);
    EXPECT_NEAR(fit->coefficients[0], 2, 1e-14);
    EXPECT_NEAR(fit->coefficients[1], 1, 1e-14);
    EXPECT_EQ(fit->from, 0);
    EXPECT_EQ(fit->to, 3);
    EXPECT_NEAR(fit->deviation, 0, 1e-14);
}

TEST(Fit, WhatIsRefused) {
    const auto why = [](const std::vector<double>& x, const std::vector<double>& y, int degree) {
        std::string error;
        EXPECT_FALSE(tables::fitPolynomial(x, y, degree, &error));
        return error;
    };
    EXPECT_EQ(why({1, 2}, {1, 2}, -1), "the degree of a fit goes from 0 to 20");
    EXPECT_EQ(why({1, 2}, {1, 2}, 21), "the degree of a fit goes from 0 to 20");
    EXPECT_EQ(why({1, 2}, {1}, 1), "a fit needs as many x as y, not 2 and 1");
    EXPECT_EQ(why({}, {}, 1), "there is no point to fit");
    EXPECT_EQ(why({std::nan("")}, {1}, 1), "there is no point to fit");
    EXPECT_EQ(why({0, 0}, {1, 2}, 1), "the powers of x that the fit needs are all 0");
    EXPECT_EQ(why({1e200, 2e200}, {1, 2}, 2), "the powers of x that the fit needs are too large");
}
