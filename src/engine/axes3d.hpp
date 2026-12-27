// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/axes3d.py (Axes3D) and axis3d.py (Axis).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/artist.hpp"
#include "engine/collections.hpp"
#include "engine/lines.hpp"
#include "engine/proj3d.hpp"

#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Axis;
class Renderer;
class Text;
class Tick;

// What an Axes with projection='3d' has besides what any Axes has. Its own view is the pane where the scene is projected; its x, y
// and z axes are the x axes of three Axes that are never drawn (all three are XAxis in matplotlib, and z keeps its limits in the
// x of a box), so that limits, scales, ticks and sharing are those of any axis.
class Axes3DState {
public:
    explicit Axes3DState(Axes& owner);
    ~Axes3DState();

    Axis& axis(std::size_t which);              // 0, 1, 2: x, y, z
    Axes& holder(std::size_t which) { return *parts_[which].axes; }
    void clearAll();                            // Axes3D.clear
    void clear();                               // the end of Axes3D.clear
    void setBoxAspect(const std::optional<proj3d::Vec3>& aspect, double zoom);
    // set_aspect: the axes of `equal` with one length for one unit, by the box's sides or (datalim) by the limits
    void setAspect(const std::string& aspect, const std::vector<std::size_t>& equal, bool datalim);
    // view_init, of all that share the view too when `shared`; the group that sharing makes
    void setView(double elev, double azim, double roll, int vertical, bool shared);
    void shareView(Axes3DState& other);
    bool sharesView() const { return viewers_ && viewers_->size() > 1; }
    Axes3DState* viewOf = nullptr;
    void marginsOfXY(Axes& z);  // z's empty data as that of x and y (_set_axis_scale)
    std::array<std::optional<std::array<double, 2>>, 3> restore;  // _auto_aspect_restore_limits: what 'auto' goes back to
    // get_proj, kept in `projection` for what is drawn
    proj3d::Projection projectionOf(const proj3d::View& seen);  // (with these limits; get_proj)
    const proj3d::Matrix4& project();
    // the points of the data on the pane with their depth, through the scales (_scale_proj_transform_vectors)
    std::vector<proj3d::Vec3> onPane(const std::vector<proj3d::Vec3>& data);
    proj3d::Vec3 projected(const proj3d::Vec3& at) const;  // of a point as the scales give it (_proj_transform_vec)
    // the same, of a line or of markers: NaN what the scales cannot take, what is outside the limits (`clip`) and, in
    // perspective, what is outside the view (_scale_proj_transform_clip)
    std::vector<proj3d::Vec3> inFront(const std::vector<proj3d::Vec3>& data, bool clip);
    bool drawable(const proj3d::Vec3& at);  // not _scale_invalid_mask
    bool inView(const proj3d::Vec3& at);    // not _viewlim_mask
    std::array<double, 3> paneLocations();  // where the plane drawn across each axis is, as the scales give it (active_pane)
    static double textAngle(double degrees);  // _norm_text_angle
    // auto_scale_xyz: the limits grow to these points; `had`: the Axes had data before
    void autoscale(const std::vector<proj3d::Vec3>& data, bool had);
    void autoscaleApart(const std::array<std::vector<double>, 3>& data, bool had);  // x, y and z of other lengths
    // add_line: the smallest x above 0 of the lines, which the logarithmic and logit axes, of x, y and z, take for data that is not
    void lineAdded(const std::vector<double>& x, const std::vector<double>& y);
    // the artists on the pane, and those with a depth in its order (Axes3D.draw)
    void projectArtists();
    // the panes, then the grids, then the axes
    void drawAxes(Renderer& renderer);
    // Axis.get_tightbbox of one of the three
    std::optional<transforms::Bbox> tightbbox(std::size_t which, Renderer& renderer, bool forLayoutOnly);

    proj3d::View view;
    std::array<double, 3> initial{30, -60, 0};  // elev, azim, roll of the constructor, which view_init goes back to
    proj3d::Projection projection{};
    bool computedZorder = true, axisOn = true, drawGrid = true;

    struct AxisOptions {
        std::string tickPosition = "default", labelPosition = "default";  // lower, upper, both, default, none
        std::optional<bool> rotateLabel;                                  // none: a label of more than four characters
        colors::Rgba paneColor{};
    };
    std::array<AxisOptions, 3> options;
    void setPaneColor(std::size_t which, const colors::Rgba& color);

private:
    struct Part {
        std::unique_ptr<Axes> axes;
        std::unique_ptr<Line2D> line;
        std::unique_ptr<Polygon> pane;
        std::unique_ptr<LineCollection> gridlines;
        std::array<double, 2> tickWidth{};  // major, minor
    };
    // _get_coord_info: the smallest and largest corner in the scales' coordinates, the projected cube, and which of the two
    // parallel planes across each axis is the farther
    struct Corners {
        proj3d::Vec3 mins, maxs;
        std::vector<proj3d::Vec3> cube;
        std::array<bool, 3> highs;
    };
    struct Edge {
        proj3d::Vec3 from, to;
        std::string position;
    };
    Corners corners();
    proj3d::Vec3 bound(std::size_t end);  // the lower (0) or upper (1) bounds of the data
    std::vector<Edge> edges(std::size_t which, const Corners& c, const std::string& position) const;
    std::size_t tickDirection(std::size_t which, const std::string& position) const;
    void drawPane(std::size_t which, const Corners& c, Renderer& renderer);
    void drawGridOf(std::size_t which, const Corners& c, Renderer& renderer);
    // _update_all_positions: what an axis has is moved to each of its places, one after another, and `then` is told of it: the line,
    // the ticks and the offset's text, or the label
    struct Placed {
        Line2D* line;
        const std::vector<Tick*>* ticks;
        Text *offset, *label;
    };
    void place(std::size_t which, const Corners& c, const std::function<void(const Placed&)>& then);
    void drawAxis(std::size_t which, const Corners& c, Renderer& renderer);

    Axes& owner_;
    std::array<Part, 3> parts_;
    std::string aspect_ = "auto";
    bool boxAdjusts_ = true;
    std::shared_ptr<std::vector<Axes3DState*>> viewers_;
    bool projected_ = false;
    double leastOfLines_ = std::numeric_limits<double>::infinity();
};

}  // namespace calculate_plot::engine
