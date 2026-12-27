// Derived from Matplotlib 3.11.2: lib/matplotlib/artist.py, lib/matplotlib/patches.py (Patch,
// Rectangle, Polygon, StepPatch, Wedge, Shadow), lib/matplotlib/lines.py (dash patterns), lib/matplotlib/cbook.py
// (contiguous_regions).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colors.hpp"
#include "engine/renderer.hpp"
#include "transforms/transforms.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

// The dash pattern of a named line style ((offset, dashes)), unscaled; lines._get_dash_pattern.
std::pair<double, std::optional<std::vector<double>>> dashPattern(const std::string& style, const rc::Params& rc);
// the same of (offset, on-off sequence): the offset within one cycle of the pattern
std::pair<double, std::optional<std::vector<double>>> dashPattern(double offset, const std::optional<std::vector<double>>& onoff);
// lines._scale_dashes: dashes scaled by the line width when rcParams["lines.scale_dashes"].
std::pair<double, std::optional<std::vector<double>>> scaleDashes(
    const std::pair<double, std::optional<std::vector<double>>>& pattern, double linewidth, const rc::Params& rc);

// lines._get_inverse_dash_pattern: the dashes that fill the gaps of a pattern
std::pair<double, std::optional<std::vector<double>>> inverseDashes(double offset, const std::vector<double>& dashes);

class Artist3D;
class PathEffect;
using PathEffects = std::vector<std::shared_ptr<const PathEffect>>;

class Artist {
public:
    explicit Artist(const rc::Params& rc);  // its sketch and path effects are the rcParams'
    virtual ~Artist() = default;
    virtual void draw(Renderer& renderer) = 0;
    const rc::Params& rc() const { return rc_; }

    bool visible = true;
    std::optional<double> alpha;
    bool clipOn = true;
    transforms::BboxPtr clipBox;
    std::optional<ClipPath> clipPath;
    std::optional<std::string> gid, url;
    std::optional<bool> snap;
    std::optional<bool> drawnSnap(const Renderer& renderer) const;  // get_snap: off where rcParams["path.snap"] is
    std::optional<std::array<double, 3>> sketch;
    PathEffects pathEffects;  // set_path_effects
    double zorder = 0;
    bool animated = false;  // set_animated: a save draws it all the same, but for one of the figure itself
    std::string label;
    std::shared_ptr<Artist3D> in3d;  // of an artist of an Axes3D: its place in space
    // set_rasterized: drawn as an image by renderers that mix vector and raster output (SVG)
    bool rasterized = false;
    transforms::TransformPtr transform = std::make_shared<transforms::IdentityTransform>();
    bool inLayout = true;  // get_in_layout()
    bool transformSet = false;  // is_transform_set()
    // sticky_edges: data values autoscaling margins do not cross (bars stand on their base)
    std::vector<double> stickyX, stickyY;
    bool inAutoscale = false;  // _in_autoscale: Axes.relim counts it (the Axes' adding calls that grow the data limits set it)

protected:
    void setGcClip(GC& gc) const;  // Artist._set_gc_clip
    const rc::Params& rc_;
};

class Patch : public Artist {
public:
    explicit Patch(const rc::Params& rc);
    // set_edgecolor / set_facecolor: a colour (a name or its parts), or None for the default
    void setEdgecolor(const std::optional<colors::Spec>& color);
    void setFacecolor(const std::optional<colors::Spec>& color);
    void setLinewidth(std::optional<double> w);
    void setLinestyle(const std::string& style);
    // set_linestyle((offset, onoff)): a dash pattern (onoff None: solid); unlike 'None' it keeps the edge
    void setDashPattern(double offset, const std::optional<std::vector<double>>& onoff);
    void setHatchLinewidth(double w, bool integer) { hatchLinewidth_ = w, hatchLinewidthInt_ = integer; }
    virtual Path path() const = 0;
    virtual transforms::TransformPtr patchTransform() const { return std::make_shared<transforms::IdentityTransform>(); }
    transforms::TransformPtr fullTransform() const { return onPane ? transform : transforms::compose(patchTransform(), transform); }  // get_transform
    std::shared_ptr<const Path> onPane;                          // of a patch in space: its path as the view shows it, in the pane
    Path shownPath() const { return onPane ? *onPane : path(); }
    void draw(Renderer& renderer) override;
    // _draw_paths_with_artist_properties: the paths (each with its transform and face, or none) drawn with
    // the patch's look, in one group
    struct DrawPathArgs {
        Path path;
        transforms::Matrix transform;
        std::optional<std::vector<double>> face;
    };
    void drawPaths(Renderer& renderer, const std::vector<DrawPathArgs>& args);
    // get_window_extent: Path.get_extents of the path through get_transform() (its MOVETO and LINETO
    // vertices; Bbox.null() without any)
    transforms::Bbox windowExtent() const;
    // contains(event at (x, y)): the point in the path (each subpath from a MOVETO) through get_transform(),
    // grown by the radius _process_radius picks (the line width, or 0 without a visible edge)
    bool containsPoint(double x, double y) const;

    bool antialiased;
    std::string capstyle = "butt";
    std::string joinstyle = "miter";

    // _edge_default (a class's own, as FancyArrow's): an edge of rcParams["patch.edgecolor"] by default; the edge
    // colour made again
    void setEdgeDefault(bool on) {
        edgeDefault_ = on;
        setEdgecolor(std::nullopt);
    }
    // Patch.set_alpha: the colours are made again (`isInt`: the alpha was a Python int)
    void setAlpha(std::optional<double> a, bool isInt = false);
    // What HandlerPolyCollection._update_prop sets directly: the resolved colours (no alpha applied)
    void setResolvedColors(const colors::Rgba& face, const colors::Rgba& edge) {
        facecolor_ = face;
        edgecolor_ = edge;
        faceAlphaInt_ = edgeAlphaInt_ = false;  // (rows of NumPy arrays)
        faceNumpy_ = true;
    }
    double linewidth() const { return linewidth_; }
    const std::string& linestyle() const { return linestyle_; }  // get_linestyle: a name, or "dash pattern"
    const std::pair<double, std::optional<std::vector<double>>>& unscaledDashes() const { return unscaledDashes_; }
    bool fill() const { return fill_; }                            // get_fill
    const colors::Rgba& edgecolorRgba() const { return edgecolor_; }  // get_edgecolor()
    const colors::Rgba& facecolorRgba() const { return facecolor_; }  // get_facecolor()
    // The colours as they were set and as they resolved, to put back what a save changes for a while
    struct Colors {
        std::optional<colors::Spec> originalEdge, originalFace;
        colors::Rgba edge, face;
    };
    Colors colorState() const { return {originalEdgecolor_, originalFacecolor_, edgecolor_, facecolor_}; }
    void setColorState(const Colors& c) {
        originalEdgecolor_ = c.originalEdge, originalFacecolor_ = c.originalFace;
        edgecolor_ = c.edge, facecolor_ = c.face;
    }
    void setFill(bool b);
    void updateFrom(const Patch& other);  // Patch.update_from, for the handle of a legend
    // set_hatch: the pattern ('/', 'x', 'o'...), or None for none; an empty one draws none either
    // (`numpy`: the pattern is a np.str_, as bar's hatches are: an SVG hatch id prints it so)
    void setHatch(const std::optional<std::string>& hatch, bool numpy = false) {
        hatch_ = hatch;
        hatchNumpy_ = numpy;
    }
    const std::optional<std::string>& hatch() const { return hatch_; }
    // What HandlerPolyCollection._update_prop sets directly: the hatch and its resolved colour
    void setResolvedHatch(const std::optional<std::string>& hatch, const colors::Rgba& color, bool numpy) {
        hatch_ = hatch;
        hatchNumpy_ = numpy;
        hatchFollowsEdge_ = false;
        hatchcolor_ = color;
    }
    // set_hatchcolor: a colour, 'edge' (the edge colour when drawn), or None for rcParams["hatch.color"]
    void setHatchcolor(const std::optional<colors::Spec>& color);
    std::vector<double> hatchcolor() const;  // get_hatchcolor()
    // set_edgegapcolor: the colour of the gaps of a dashed edge, with the alpha of the moment (a later one does not
    // change it); none: not filled
    void setEdgegapcolor(const std::optional<colors::Spec>& color);

protected:
    void applyEdgecolor();
    void applyFacecolor();
    void applyHatchcolor();
    std::optional<std::string> hatch_;
    bool hatchNumpy_ = false;
    std::optional<colors::Spec> originalHatchcolor_;
    bool hatchFollowsEdge_ = false;  // _hatch_color == 'edge'
    colors::Rgba hatchcolor_{};
    double hatchLinewidth_ = 0;     // rcParams["hatch.linewidth"] when made
    bool hatchLinewidthInt_ = false;
    bool alphaInt_ = false;          // the alpha was given as a Python int
    bool faceAlphaInt_ = false, edgeAlphaInt_ = false;  // colors::alphaIsInt of each
    bool faceNumpy_ = false;  // the face colour is a tuple of NumPy floats
    bool fill_ = true;
    bool edgeDefault_ = false;
    std::optional<colors::Spec> originalEdgecolor_, originalFacecolor_;
    colors::Rgba edgecolor_{}, facecolor_{};
    std::optional<colors::Rgba> gapcolor_;
    double linewidth_ = 0;
    std::string linestyle_ = "solid";
    std::pair<double, std::optional<std::vector<double>>> unscaledDashes_{0.0, std::nullopt}, dashes_{0.0, std::nullopt};
};

// patches.Shadow: another patch's path and look, darkened (shade), half transparent, and shifted by
// (ox, oy) points.
// How a shadow is made: Shadow(patch, ox, oy, shade=, **kwargs), the keywords as what sets them on it
struct ShadowStyle {
    double ox = 0, oy = 0, shade = 0.7;
    std::function<void(Patch&)> set;
};

class Shadow : public Patch {
public:
    Shadow(const rc::Params& rc, const Patch& patch, double ox, double oy, double shade = 0.7);
    Path path() const override { return patch_.path(); }
    transforms::TransformPtr patchTransform() const override;  // the patch's, then the shift
    void draw(Renderer& renderer) override;                    // _update_transform, then Patch.draw

private:
    const Patch& patch_;
    double ox_, oy_;
    double oxPixels_ = 0, oyPixels_ = 0;
};

class Rectangle : public Patch {
public:
    Rectangle(const rc::Params& rc, double x0, double y0, double width, double height, double angle = 0.0);
    // rotation_point: what it turns about: its corner ('xy'), its centre, or a point
    bool aboutCenter = false;
    std::optional<std::array<double, 2>> about;
    // Path.unit_rectangle(), the one path all rectangles share: its _interpolation_steps are what bar (100) and
    // axhspan / axvspan (180) set last on it in the figure (`unitSteps`; 1 when not set)
    Path path() const override {
        Path p = Path::unitRectangle(rc_);
        if (unitSteps) p.interpolationSteps = *unitSteps;
        return p;
    }
    transforms::TransformPtr patchTransform() const override;

    double x0, y0, width, height, angle;
    std::shared_ptr<const int> unitSteps;
};

// patches.Polygon(xy, closed=): the vertices as given. A closed polygon gets its first vertex again at
// the end unless it is there already (then the path is closed); an unclosed one loses a last vertex
// equal to the first. `closed` is the value given: Python's None counts as not closed but is not
// equal to False (set_closed(None) then makes the vertices again).
class Polygon : public Patch {
public:
    Polygon(const rc::Params& rc, std::vector<double> xy, std::optional<bool> closed);
    Path path() const override { return path_; }
    void setClosed(bool closed);              // set_closed(bool(closed))
    void setXY(std::vector<double> xy);       // set_xy: x0, y0, x1, y1, ...
    const std::vector<double>& xy() const { return *path_.vertices; }  // get_xy: the path's vertices

private:
    std::optional<bool> closed_;
    Path path_;
};

// The baseline of a StepPatch: None, one value, or one per step.
struct StepBaseline {
    enum Kind { None, Scalar, Array } kind = Scalar;
    std::vector<double> values{0.0};
};

// StepPatch._update_path: for each run of steps whose value (and baseline) is not NaN, the edges
// repeated, the values repeated, down to the baseline at both ends (closed back along an array
// baseline; open without one); x and y swapped for horizontal steps. False with matplotlib's message.
bool stepPatchPath(const std::vector<double>& values, const std::vector<double>& edges, const StepBaseline& baseline,
                   bool vertical, const rc::Params& rc, Path* out, std::string* error);

// patches.StepPatch: a PathPatch of those steps (made by stairs).
class StepPatch : public Patch {
public:
    StepPatch(const rc::Params& rc, Path path) : Patch(rc), path_(std::move(path)) {}
    Path path() const override { return path_; }
    // (made by the constructor: what set_data changes)
    struct Data {
        std::vector<double> values, edges;
        StepBaseline baseline;
        bool vertical = true;
    };
    std::optional<Data> data;
    void setPath(Path path) { path_ = std::move(path); }

private:
    Path path_;
};

// patches.PathPatch: a patch of a given path (boxplot's boxes).
class PathPatch : public Patch {
public:
    PathPatch(const rc::Params& rc, Path path) : Patch(rc), path_(std::move(path)) {}
    Path path() const override { return path_; }
    void setPath(Path path) { path_ = std::move(path); }

private:
    Path path_;
};

// patches.Wedge(center, r, theta1, theta2, width): the arc of the circle from theta1 to theta2 degrees,
// closed through the centre (a full circle when they are 360 apart), or an annulus `width` wide.
class Wedge : public Patch {
public:
    Wedge(const rc::Params& rc, double cx, double cy, double r, double theta1, double theta2,
          std::optional<double> width = std::nullopt);
    Path path() const override { return path_; }
    // the vertices and codes of that path
    static void pathData(double cx, double cy, double r, double theta1, double theta2, std::optional<double> width,
                         std::vector<double>* vertices, std::vector<unsigned char>* codes);
    // set_center, set_radius, set_theta1, set_theta2, set_width: the path made again (a new path)
    void set(double cx, double cy, double r, double theta1, double theta2, std::optional<double> width);
    double cx, cy, r, theta1, theta2;
    std::optional<double> width;

private:
    Path path_;
};

}  // namespace calculate_plot::engine
