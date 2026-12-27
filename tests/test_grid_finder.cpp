// The levels and labels of the angle grids of mpl_toolkits.axisartist against matplotlib 3.11.2 (tests/oracle/angles.json, by
// tools/oracle/make_angles.py), and the ranges its extreme finders give.
#include "engine/grid_finder.hpp"
#include "support/json.hpp"
#include "support/raised.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

namespace engine = calculate_plot::engine;
namespace transforms = calculate_plot::transforms;

TEST(GridFinder, AnglesHaveMatplotlibsLevelsAndLabels) {
    std::ifstream in(std::filesystem::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/oracle/angles.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    const auto cases = calculate_plot::support::parseJson(text.str(), nullptr);
    ASSERT_TRUE(cases.has_value());
    ASSERT_GT(cases->size(), 1500u);
    int wrong = 0;
    for (const auto& c : cases->items()) {
        const std::string kind = c[0].asString();
        const auto unit = kind[0] == 'H' ? engine::AngleUnit::Hours : engine::AngleUnit::Degrees;
        const double threshold = kind.back() == 'S' ? 3600 : kind.back() == 'M' ? 60 : 1;
        const auto got = engine::angleLocator(unit, c[1].asNumber(), c[2].asBool(), threshold)(c[3].asNumber(), c[4].asNumber());
        std::vector<double> levels;
        for (const auto& l : c[5].items()) levels.push_back(l.asNumber());
        std::vector<std::string> labels;
        for (const auto& l : c[7].items()) labels.push_back(l.asString());
        const bool right = got.levels == levels && got.factor == c[6].asNumber() &&
                           engine::angleFormatter(unit)(got.factor, got.levels, got.integers) == labels;
        if (!right && ++wrong <= 5)
            ADD_FAILURE() << kind << " bins " << c[1].asNumber() << " last " << c[2].asBool() << " from " << c[3].asNumber() << " to "
                          << c[4].asNumber() << ": factor " << got.factor << " and not " << c[6].asNumber() << ", "
                          << got.levels.size() << " levels and not " << levels.size();
    }
    EXPECT_EQ(wrong, 0);
}

// A step that the tables do not have is an IndexError in matplotlib
TEST(GridFinder, ARangeTooWideForTheTablesIsRefused) {
    const auto why = [](engine::AngleUnit unit, double width) {
        calculate_plot::support::raised().clear();
        engine::angleLocator(unit, 1, true, 3600)(0, width);
        return std::exchange(calculate_plot::support::raised(), {});
    };
    EXPECT_EQ(why(engine::AngleUnit::Degrees, 520), "");
    EXPECT_EQ(why(engine::AngleUnit::Degrees, 520.5), "list index out of range");
    EXPECT_EQ(why(engine::AngleUnit::Hours, 36 * 15), "");
    EXPECT_EQ(why(engine::AngleUnit::Hours, 36.5 * 15), "list index out of range");
}

TEST(GridFinder, FixedLevelsAreThoseWithinTheRange) {
    const auto locator = engine::gridFixedLocator({0, 1, 2, 3, 4});
    EXPECT_EQ(locator(1, 3).levels, (std::vector<double>{1, 2, 3}));  // (its ends too)
    EXPECT_EQ(locator(3, 1).levels, (std::vector<double>{1, 2, 3}));
    EXPECT_EQ(locator(1.5, 1.7).levels, std::vector<double>{});
}

// Two coordinates that are not finite together
class Holes : public transforms::Transform {
public:
    transforms::Matrix matrix() const override { return {}; }
    bool isAffine() const override { return false; }
    bool isAffine2DBase() const override { return false; }
    std::array<double, 2> transformNonAffine(double x, double y) const override {
        const double inf = std::numeric_limits<double>::infinity();
        return {x > 7 ? inf : x, y > 7 ? inf : y};
    }
    transforms::TransformPtr inverted() const override { return std::make_shared<Holes>(); }
};

TEST(GridFinder, TheRangeIsThatOfTheFinitePoints) {
    const std::array<double, 4> box{0, 0, 9, 9};
    const auto whole = engine::simpleExtremes(10, 4)(transforms::IdentityTransform(), box);
    const std::array<double, 4> want{-0.9, -2.25, 9.9, 11.25};  // wider by 2 / 10 and by 2 / 4
    for (std::size_t i = 0; i < 4; ++i) EXPECT_NEAR(whole[i], want[i], 1e-12) << i;
    const auto wide = engine::simpleExtremes(10, 4)(transforms::IdentityTransform(), {0, 20, 9, 30});
    const std::array<double, 4> other{-0.9, 17.5, 9.9, 32.5};
    for (std::size_t i = 0; i < 4; ++i) EXPECT_NEAR(wide[i], other[i], 1e-12) << i;
    // a point with one coordinate at infinity counts for neither: x to 7 and y to 7 (of 0, 1, ... 9)
    const auto cut = engine::simpleExtremes(10, 10)(Holes(), box);
    const std::array<double, 4> finite{-0.7, -0.7, 7.7, 7.7};
    for (std::size_t i = 0; i < 4; ++i) EXPECT_NEAR(cut[i], finite[i], 1e-12) << i;
}

}  // namespace
