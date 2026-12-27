// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/grid_finder.py (GridFinder, ExtremeFinderSimple, MaxNLocator,
// FixedLocator, FormatterPrettyPrint, DictFormatter), angle_helper.py (the locators and formatters of angles, ExtremeFinderCycle)
// and floating_axes.py (ExtremeFinderFixed).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "axes/ticker.hpp"
#include "support/pylambda.hpp"
#include "transforms/transforms.hpp"

#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

// The levels a grid has between two values: each divided by the factor is a value
struct GridLevels {
    std::vector<double> levels;
    double factor = 1;
    bool integers = false;  // NumPy's array of them holds integers
    std::vector<double> values() const;
};
using GridLocator = std::function<GridLevels(double v1, double v2)>;
using GridFormatter = std::function<std::vector<std::string>(double factor, const std::vector<double>& levels, bool integers)>;

GridLocator gridMaxNLocator(axes::MaxNLocator locator);
GridLocator gridFixedLocator(std::vector<double> locs);
enum class AngleUnit { Degrees, Hours };
// LocatorDMS, LocatorDM, LocatorD (threshold 3600, 60, 1), and of hours LocatorHMS, LocatorHM, LocatorH
GridLocator angleLocator(AngleUnit unit, double nbins, bool includeLast, double threshold);
GridFormatter prettyFormatter(axes::ScalarFormatter::Settings settings);
GridFormatter dictFormatter(std::vector<std::pair<double, std::string>> labels, GridFormatter fallback);
GridFormatter angleFormatter(AngleUnit unit);  // FormatterDMS, FormatterHMS

// _find_transformed_bbox: the range x0, y0, x1, y1 of the grid's coordinates over a box
using ExtremeFinder = std::function<std::array<double, 4>(const transforms::Transform& inverse, const std::array<double, 4>& box)>;
struct CycleLimits {
    std::optional<double> lonCycle = 360.0, latCycle;
    std::optional<std::array<double, 2>> lonMinMax, latMinMax = std::array<double, 2>{-90, 90};
};
ExtremeFinder simpleExtremes(int nx, int ny);
ExtremeFinder cycleExtremes(int nx, int ny, const CycleLimits& limits);

// _User2DTransform: two functions of x and y, there and back, each of two values
class FunctionPairTransform : public transforms::Transform {
public:
    using Pair = std::array<std::shared_ptr<const support::PyLambda>, 2>;
    FunctionPairTransform(Pair forward, Pair backward) : forward_(std::move(forward)), backward_(std::move(backward)) {}
    transforms::Matrix matrix() const override { return {}; }
    bool isAffine() const override { return false; }
    bool isAffine2DBase() const override { return false; }
    std::array<double, 2> transformNonAffine(double x, double y) const override;
    transforms::TransformPtr inverted() const override { return std::make_shared<FunctionPairTransform>(backward_, forward_); }

private:
    Pair forward_, backward_;
};

struct GridFinder {
    transforms::TransformPtr transform;
    ExtremeFinder extremes;
    GridLocator locator[2];
    GridFormatter formatter[2];

    using Line = std::vector<std::array<double, 2>>;
    // _get_raw_grid_lines, of one coordinate: 0 the lines of constant longitude
    std::vector<Line> lines(int nth, const std::vector<double>& values, const std::array<double, 4>& range) const;
    struct Tick {
        double level;
        std::array<double, 2> at;
        double angle;
        std::string label;
    };
    struct Info {
        std::vector<Line> lines;
        std::array<std::vector<Tick>, 4> ticks;  // left, right, bottom, top
    };
    std::array<Info, 2> info(const std::array<double, 4>& box) const;  // get_grid_info: of longitude, of latitude
};

std::vector<double> evenly(double start, double stop, int num);  // np.linspace

}  // namespace calculate_plot::engine
