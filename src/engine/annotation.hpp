// Derived from Matplotlib 3.11.2: lib/matplotlib/text.py (_AnnotationBase, Annotation).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/arrows.hpp"
#include "engine/text.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Figure;

// A coordinate system of an annotation: one name ('data', 'axes fraction', 'figure pixels', 'offset
// points', ...), an artist's box (bar_label's labels in the middle of their bars too) or a transform; or one of
// these for x and one for y.
struct AnnotationCoords {
    struct One {
        std::string name;                                 // '' for the two others
        std::function<transforms::Bbox(Renderer&)> box;   // an artist's window extent: fractions of it
        transforms::TransformPtr transform;
    };
    std::vector<One> parts;  // one, or one for x and one for y
    static AnnotationCoords named(const std::string& name) { return {{{name, nullptr, nullptr}}}; }
    bool isData() const { return parts.size() == 1 && parts[0].name == "data"; }  // (xycoords == "data")
};

// Why `name` is not a coordinate system matplotlib takes (or one not supported yet); "" when it is.
// `offset`: whether 'offset ...' may be used (textcoords, not xycoords).
std::string annotationCoordsError(const std::string& name, bool offset);

// _AnnotationBase: the annotated point and the coordinate systems positions are given in
class AnnotationBase {
public:
    virtual ~AnnotationBase() = default;
    // _check_xy: whether it is drawn (with annotation_clip True, or None and xycoords 'data': the
    // annotated point in the Axes)
    bool checkXY(Renderer& renderer);

protected:
    AnnotationBase(Axes* axes, const Figure* figure, std::array<double, 2> xy, AnnotationCoords xycoords, std::optional<bool> clip)
        : noteAxes_(axes), noteFigure_(figure), xy_(xy), xycoords_(std::move(xycoords)), clip_(clip) {}
    virtual double fontPoints() const = 0;  // get_size
    transforms::TransformPtr coordsTransform(Renderer& renderer, const AnnotationCoords& coords);  // _get_xy_transform
    transforms::TransformPtr oneTransform(Renderer& renderer, const AnnotationCoords::One& coords);
    std::array<double, 2> positionXY(Renderer& renderer);  // _get_position_xy: the annotated point in pixels
    Axes* noteAxes_;
    const Figure* noteFigure_;
    std::array<double, 2> xy_;
    AnnotationCoords xycoords_;
    std::optional<bool> clip_;
};

// Annotation(text, xy, xytext, xycoords, textcoords, annotation_clip): a Text at xytext in the text
// coordinates, which may be relative to xy in its own; drawn only where _check_xy allows.
class Annotation : public Text, public AnnotationBase {
public:
    Annotation(const rc::Params& rc, Axes& axes, std::string s, std::array<double, 2> xy, std::array<double, 2> xytext,
               AnnotationCoords xycoords, AnnotationCoords textcoords, std::optional<bool> clip);
    void draw(Renderer& renderer) override;
    transforms::Bbox windowExtent(Renderer& renderer) override;
    // arrowprops: the arrow from the text to xy. With an arrow style ('arrowstyle' given), the arrow starts
    // at relpos of the text's box; without one it is a 'simple' arrow made from width, headwidth and
    // headlength (points), shrunk by `shrink` of its length, from the side of the text nearest xy.
    struct ArrowProps {
        bool hasArrowstyle = false;
        std::optional<double> mutationScale;
        double shrink = 0.0, width = 4, headwidth = 12, headlength = 12;
        bool patchAGiven = false;  // the arrow starts at the edge of this one (none for None), not of the text's box
        bezier::Inside patchA;
    };
    void setArrow(std::unique_ptr<FancyArrowPatch> arrow, const ArrowProps& props, std::array<double, 2> relpos);
    FancyArrowPatch* arrow() { return arrow_.get(); }
    void setTextcoords(AnnotationCoords coords) { textcoords_ = std::move(coords); }  // set_anncoords

private:
    double fontPoints() const override { return font.size; }
    void updatePositions(Renderer& renderer);  // the text's transform: the text coordinates'
    AnnotationCoords textcoords_;
    std::unique_ptr<FancyArrowPatch> arrow_;
    ArrowProps arrowProps_;
    std::array<double, 2> arrowRelpos_{0.5, 0.5};
    std::unique_ptr<Rectangle> patchA_;
};

// patches.ConnectionPatch: an arrow between two points, each in a coordinate system of its own: 'data' of an Axes,
// 'axes fraction', 'figure pixels'... (measured from the right or the top when negative), 'polar'.
class ConnectionPatch : public FancyArrowPatch {
public:
    struct End {
        std::array<double, 2> xy{};
        std::string coords;
        Axes* axes = nullptr;  // axesA / axesB; none: the Axes the patch is in
        transforms::TransformPtr transform;  // coordsA / coordsB: a transform, `coords` then empty
    };
    ConnectionPatch(const rc::Params& rc, End a, End b);
    static bool validCoords(const std::string& coords);
    void draw(Renderer& renderer) override;
    std::optional<bool> annotationClip;
    Axes* axes = nullptr;      // where it was added
    Figure* figure = nullptr;

protected:
    bool ends(bezier::Point* a, bezier::Point* b, std::string* error) const override;

private:
    bool position(const End& end, bezier::Point* out, std::string* error) const;  // _get_xy
    End a_, b_;
};

}  // namespace calculate_plot::engine
