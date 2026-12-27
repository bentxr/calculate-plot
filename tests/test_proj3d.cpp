// The projection of 3D axes equals matplotlib 3.11.2's (tests/oracle/proj3d.json): the matrix and the viewing axes of 400 views, and
// the points through it, one alone and several, which NumPy multiplies in different orders. Exact where the C library is glibc.
#include "engine/proj3d.hpp"
#include "support/json.hpp"
#include "trace_compare.hpp"

#include <gtest/gtest.h>

#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace p = calculate_plot::engine::proj3d;
using calculate_plot::support::Json;

namespace {

Json load() {
    std::ifstream in(std::filesystem::path(CALCULATE_PLOT_SOURCE_DIR) / "tests/oracle/proj3d.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    auto oracle = calculate_plot::support::parseJson(text.str(), nullptr);
    EXPECT_TRUE(oracle.has_value());
    return *oracle;
}

double hex(const Json& j) { return std::strtod(j.asString().c_str(), nullptr); }

template <class To> void read(const Json& from, To* to) {
    for (std::size_t i = 0; i < to->size(); ++i) (*to)[i] = hex(from.items()[i]);
}

// (the sign of a zero counts too)
void expectSame(double expected, double actual, const std::string& where) {
    EXPECT_TRUE(calculate_plot::testing_support::sameNumber(expected, actual)) << where << ": " << expected << " vs " << actual;
}

}  // namespace

TEST(Proj3d, TheMatrixOfEveryView) {
    const Json oracle = load();
    int n = 0;
    for (const Json& o : oracle.find("views")->items()) {
        const std::string where = "view " + std::to_string(n++);
        p::View view;
        view.elev = hex(*o.find("elev")), view.azim = hex(*o.find("azim")), view.roll = hex(*o.find("roll"));
        view.vertical = int(o.find("vertical")->asNumber());
        view.focalLength = hex(*o.find("focal"));
        read(*o.find("box"), &view.boxAspect);
        std::array<double, 6> limits{};
        read(*o.find("limits"), &limits);
        const p::Projection got = p::projection(view, limits);
        const auto& matrix = o.find("M")->items();
        for (std::size_t i = 0; i < 16; ++i) expectSame(hex(matrix[i]), got.matrix[i / 4][i % 4], where + " M" + std::to_string(i));
        const auto& axes = o.find("axes")->items();
        const p::Vec3 of[] = {got.axes.u, got.axes.v, got.axes.w};
        for (std::size_t i = 0; i < 9; ++i) expectSame(hex(axes[i]), of[i / 3][i % 3], where + " axes" + std::to_string(i));
        // (the points through matplotlib's own matrix)
        p::Matrix4 m{};
        for (std::size_t i = 0; i < 16; ++i) m[i / 4][i % 4] = hex(matrix[i]);
        const auto& points = o.find("points")->items();
        std::vector<p::Vec3> all(points.size() / 3);
        for (std::size_t i = 0; i < points.size(); ++i) all[i / 3][i % 3] = hex(points[i]);
        const std::vector<p::Vec3> many = p::transform(all, m), alone = p::transform({all[0]}, m);
        for (std::size_t i = 0; i < points.size(); ++i) expectSame(hex(o.find("projected")->items()[i]), many[i / 3][i % 3], where + " point" + std::to_string(i));
        for (std::size_t i = 0; i < 3; ++i) expectSame(hex(o.find("alone")->items()[i]), alone[0][i], where + " alone" + std::to_string(i));
    }
    EXPECT_EQ(n, 400);
}

TEST(Proj3d, Angles) {
    const Json oracle = load();
    for (const Json& o : oracle.find("angles")->items()) expectSame(hex(o.items()[1]), p::normAngle(hex(o.items()[0])), o.items()[0].asString());
    EXPECT_EQ(p::normAngle(180.5), -179.5);
    EXPECT_EQ(p::normAngle(180), 180);
}
