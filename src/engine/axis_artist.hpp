// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/axis_artist.py (Ticks, AxisLabel, TickLabels, GridlinesCollection,
// AxisArtist), axislines.py (the helpers of straight axes, GridHelperRectlinear, Axes, AxesZero) and axisline_style.py.
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/annotation.hpp"
#include "engine/arrows.hpp"
#include "engine/axes.hpp"
#include "engine/collections.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

// _AxisArtistHelperBase: where an axis is, and its ticks
class AxisHelper {
public:
    struct TickAt {
        std::array<double, 2> at;  // through tickTransform
        double normal, tangent;    // angles, in degrees
        std::string label;
    };
    struct LabelAt {
        std::array<double, 2> at;
        double tangent;
    };
    explicit AxisHelper(int nth) : nth_(nth) {}
    virtual ~AxisHelper() = default;
    int nth() const { return nth_; }  // the coordinate it is an axis of
    virtual void updateLim(Axes&) {}
    virtual bool setExtremes(double, double) { return false; }  // set_extremes; false for the helpers without it
    virtual Path line(Axes& axes) const = 0;
    virtual transforms::TransformPtr lineTransform(Axes& axes) const = 0;
    virtual std::optional<LabelAt> label(Axes& axes) const = 0;
    virtual transforms::TransformPtr labelTransform(Axes& axes) const = 0;
    virtual transforms::TransformPtr tickTransform(Axes& axes) const = 0;
    virtual void ticks(Axes& axes, std::vector<TickAt>* major, std::vector<TickAt>* minor) const = 0;

protected:
    int nth_;
};
std::shared_ptr<AxisHelper> fixedAxisHelper(const std::string& side);             // FixedAxisArtistHelperRectilinear
std::shared_ptr<AxisHelper> floatingAxisHelper(int nth, double value);            // FloatingAxisArtistHelperRectilinear

// Ticks: marks at points, each turned; their colour and width are those of the axis' own ticks until they are set
class AxisTicks : public Line2D {
public:
    AxisTicks(const rc::Params& rc, Axis& axis, double ticksize, std::string direction);
    void draw(Renderer& renderer) override;
    double ticksize;
    std::string direction;  // in, out, inout
    std::vector<std::pair<std::array<double, 2>, double>> places;
    bool autoColor = true, autoEdge = true, autoWidth = true;

private:
    Axis& axis_;
};

// AxisLabel: a text away from its point by a distance at an angle, and turned with it
class AxisLabelText : public Text {
public:
    AxisLabelText(const rc::Params& rc, Axis& axis, std::string text);
    virtual void setAxisDirection(const std::string& side);  // left, right, bottom, top
    virtual void setDefaultAlignment(const std::string& side);
    virtual void setDefaultAngle(const std::string& side);
    void draw(Renderer& renderer) override;
    transforms::Bbox windowExtent(Renderer& renderer) override;
    double pad = 5, externalPad = 0, refAngle = 0;
    bool autoColor = false;

protected:
    virtual colors::Rgba axisColor() const;
    void drawPlaced(Renderer& renderer);                    // LabelBase.draw
    transforms::Bbox extentPlaced(Renderer& renderer);      // LabelBase.get_window_extent
    double offsetRadius_ = 0;
    Axis& axis_;

private:
    template <class F>
    void placed(F f);
};

// TickLabels: one text drawn at each tick
class AxisTickLabels : public AxisLabelText {
public:
    AxisTickLabels(const rc::Params& rc, Axis& axis);
    void setAxisDirection(const std::string& side) override;
    void setDefaultAlignment(const std::string& side) override;
    void setDefaultAngle(const std::string& side) override;
    void invertAxisDirection();
    void draw(Renderer& renderer) override;
    std::vector<transforms::Bbox> windowExtents(Renderer& renderer);
    struct Place {
        std::array<double, 2> at;
        double angle;
        std::string label;
    };
    std::vector<Place> places;
    double axislabelPad = 0;

protected:
    colors::Rgba axisColor() const override;

private:
    std::array<double, 2> offsets(Renderer& renderer) const;  // _get_ticklabels_offsets
    std::string side_ = "bottom";
};

// AxislineStyle "->" and "-|>": the line with an arrowhead past its end
class AxisLineArrow : public FancyArrowPatch {
public:
    AxisLineArrow(const rc::Params& rc, transforms::TransformPtr lineTransform, double size);
    void setPath(Path path) { line_ = std::move(path); }
    void setLineMutationScale(double scale) { mutationScale = scale * size_; }
    void extend();  // the path in pixels, longer by the head
    void draw(Renderer& renderer) override;

private:
    transforms::TransformPtr lineTransform_;
    Path line_;
    double size_;
};

class AxisArtist : public Artist {
public:
    AxisArtist(const rc::Params& rc, Axes& axes, std::shared_ptr<AxisHelper> helper, std::optional<std::array<double, 2>> offset, const std::string& side);
    void draw(Renderer& renderer) override;
    std::optional<transforms::Bbox> tightbbox(Renderer& renderer);
    void setAxisDirection(const std::string& side);
    void setTicklabelDirection(bool plus) { ticklabelAngle_ = plus ? 0 : 180; }
    void invertTicklabelDirection();
    void setAxislabelDirection(bool plus) { axislabelAngle_ = plus ? 0 : 180; }
    struct LineStyle {
        bool filled = false;  // "-|>"
        double size = 1;
        std::optional<colors::Spec> facecolor;
    };
    void setAxislineStyle(const LineStyle& style);
    void toggle(std::optional<bool> all, std::optional<bool> ticks, std::optional<bool> ticklabels, std::optional<bool> label);
    Axes& axes() const { return axes_; }
    AxisHelper& helper() const { return *helper_; }  // get_helper
    Patch& line() const { return *line_; }

    std::unique_ptr<AxisTicks> majorTicks, minorTicks;
    std::unique_ptr<AxisTickLabels> majorTicklabels, minorTicklabels;
    std::unique_ptr<AxisLabelText> axisLabel;
    std::unique_ptr<Annotation> offsetText;

private:
    void initLine();
    void updateLine();
    void updateTicks(Renderer& renderer);
    void updateLabel(Renderer& renderer);
    Axes& axes_;
    Axis& axis_;
    std::shared_ptr<AxisHelper> helper_;
    transforms::TransformPtr offsetTransform_;
    std::unique_ptr<Patch> line_;
    std::optional<LineStyle> style_;
    double ticklabelAngle_ = 0, axislabelAngle_ = 0;
};

// What axisartist.Axes has beside an Axes: the axes it draws, by their names, and its grid
struct CurvedGrid;  // engine/grid_helper.hpp
struct AxisLines {
    bool on = true;  // toggle_axisline
    bool zero = false;  // of an AxesZero
    std::unique_ptr<Patch> plainPatch;  // of a FloatingAxes: the rectangle whose place its patch took
    std::vector<std::pair<std::string, AxisArtist*>> named;
    std::vector<std::unique_ptr<AxisArtist>> own;
    std::unique_ptr<LineCollection> grid;
    std::string gridWhich = "major", gridAxis = "both";
    std::shared_ptr<const CurvedGrid> curved;  // grid_helper: none, that of straight axes
    AxisArtist* find(const std::string& name) const;
    void put(const std::string& name, AxisArtist* artist);
    void updateGrid(Axes& axes);  // GridlinesCollection.draw: its segments
};
void makeAxisLines(Axes& axes, bool zero, std::shared_ptr<const CurvedGrid> grid = nullptr);  // axisartist.Axes(...) and AxesZero(...), of an Axes just made
void toggleAxisline(Axes& axes, bool on);
void clearAxisLines(Axes& axes);  // clear of an axisartist.Axes
void makeFloating(Axes& axes);  // floating_axes.FloatingAxes: the patch is the range of its grid
// (with a grid, the axes of a grid helper that need not be that of the Axes: its new_fixed_axis and new_floating_axis)
AxisArtist* newFixedAxis(Axes& axes, const std::string& side, std::optional<std::array<double, 2>> offset);
AxisArtist* newFixedAxis(Axes& axes, std::shared_ptr<const CurvedGrid> grid, const std::string& side, std::optional<int> nthTicks, const std::string& direction);
AxisArtist* newFloatingAxis(Axes& axes, int nth, double value, const std::string& side);
AxisArtist* newFloatingAxis(Axes& axes, std::shared_ptr<const CurvedGrid> grid, int nth, double value);

}  // namespace calculate_plot::engine
