// Derived from Matplotlib 3.11.2: lib/matplotlib/offsetbox.py (OffsetBox, HPacker, VPacker, PaddedBox, DrawingArea,
// TextArea, AuxTransformBox, AnchoredOffsetbox, AnchoredText, OffsetImage, AnnotationBbox and their helpers) and
// lib/matplotlib/image.py (BboxImage).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/annotation.hpp"
#include "engine/arrows.hpp"
#include "engine/artist.hpp"
#include "engine/image.hpp"
#include "engine/text.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Figure;

// _get_anchored_bbox: the lower left corner of `box` put at a location of `parent` (1 'upper right' to 10 'center'),
// the parent made smaller by the paddings
std::array<double, 2> anchoredBbox(int loc, const transforms::Bbox& box, const transforms::Bbox& parent, double padX, double padY);
// AnchoredOffsetbox.codes: the code of a location, or 0
int anchoredCode(const std::string& loc);

// A box laid out relative to its offset, drawn there. The boxes and artists in it belong to who made them.
class OffsetBox : public Artist {
public:
    explicit OffsetBox(const rc::Params& rc) : Artist(rc) { clipOn = false; }
    virtual transforms::Bbox bbox(Renderer& renderer) = 0;  // get_bbox
    virtual void setOffset(double x, double y) { offset_ = {x, y}; }
    virtual std::array<double, 2> offset(const transforms::Bbox& box, Renderer& renderer) { return (void)box, (void)renderer, offset_; }  // get_offset
    transforms::Bbox windowExtent(Renderer& renderer);  // get_window_extent: the box at its offset
    virtual std::vector<Artist*> contents() const { return children_; }  // get_children
    virtual void place(Axes* ax, Figure& f) { axes = ax, figure = &f; }  // axes and figure set when it is added
    std::optional<double> width, height;
    Axes* axes = nullptr;
    Figure* figure = nullptr;

protected:
    std::array<double, 2> offset_{0, 0};
    std::vector<Artist*> children_;
};

class TextArea : public OffsetBox {
public:
    TextArea(const rc::Params& rc, const std::string& s, bool multilinebaseline);
    TextArea(const rc::Params& rc, const Figure& figure, const std::string& s, bool multilinebaseline);  // (of a figure from the start)
    transforms::Bbox bbox(Renderer& renderer) override;
    void setOffset(double x, double y) override;
    void draw(Renderer& renderer) override { text.draw(renderer); }
    void place(Axes* ax, Figure& f) override;
    Text text;
    bool multilinebaseline;
    void takeTransform();  // (the text's own transform is the box's, whatever its properties said)

private:
    std::shared_ptr<transforms::Affine2D> offsetTransform_, baselineTransform_;
};

class DrawingArea : public OffsetBox {
public:
    DrawingArea(const rc::Params& rc, double width, double height, double xdescent, double ydescent);
    transforms::Bbox bbox(Renderer& renderer) override;
    void setOffset(double x, double y) override;
    void draw(Renderer& renderer) override;
    transforms::TransformPtr area() const;  // get_transform: dpi_transform + offset_transform
    void addArtist(std::unique_ptr<Artist> artist);  // (one it keeps, in its transform already)
    void add(Artist& artist);                        // add_artist
    double xdescent, ydescent;
    bool clipChildren = false;

private:
    std::shared_ptr<transforms::Affine2D> offsetTransform_, dpiTransform_;
    std::vector<std::unique_ptr<Artist>> own_;
};

// A box in a transform of its own (data coordinates, ...): as large as what is in it
class AuxTransformBox : public OffsetBox {
public:
    AuxTransformBox(const rc::Params& rc, transforms::TransformPtr aux);
    transforms::Bbox bbox(Renderer& renderer) override;
    void setOffset(double x, double y) override;
    void draw(Renderer& renderer) override;
    transforms::TransformPtr area() const;  // get_transform
    void add(Artist& artist);               // add_artist

private:
    transforms::TransformPtr aux_;
    std::shared_ptr<transforms::Affine2D> refTransform_, offsetTransform_;
};

// HPacker and VPacker
class Packer : public OffsetBox {
public:
    Packer(const rc::Params& rc, bool vertical, double pad, double sep, std::string align, std::vector<Artist*> children);
    transforms::Bbox bbox(Renderer& renderer) override { return bboxAndChildOffsets(renderer).first; }
    void draw(Renderer& renderer) override;
    // set_offset with a callable (the legend's box): (width, height, xdescent, ydescent) -> offset
    std::function<std::array<double, 2>(double, double, double, double, Renderer&)> offsetFunction;
    std::array<double, 2> offset(const transforms::Bbox& box, Renderer& renderer) override;
    void setAlign(const std::string& align) { align_ = align; }
    std::string mode = "fixed";  // or 'expand', 'equal'

private:
    std::pair<transforms::Bbox, std::vector<std::array<double, 2>>> bboxAndChildOffsets(Renderer& renderer);
    bool vertical_;
    double pad_, sep_;
    std::string align_;
};

class PaddedBox : public OffsetBox {
public:
    PaddedBox(const rc::Params& rc, OffsetBox& child, double pad, bool drawFrame);
    transforms::Bbox bbox(Renderer& renderer) override;
    void draw(Renderer& renderer) override;
    std::unique_ptr<FancyBboxPatch> patch;

private:
    double pad_;
};

// An image as large as its pixels times a zoom (OffsetImage and its BboxImage)
class OffsetImage : public OffsetBox {
public:
    class Image : public ImageBase {
    public:
        Image(const rc::Params& rc, OffsetImage& box) : ImageBase(rc), box_(box) { resample = false; }
        std::optional<Made> makeImage(Renderer& renderer, double magnification, bool unsampled) override;

    private:
        OffsetImage& box_;
    };
    explicit OffsetImage(const rc::Params& rc);
    transforms::Bbox bbox(Renderer& renderer) override;
    void draw(Renderer& renderer) override { image.draw(renderer); }
    double zoom = 1;
    bool dpiCor = true;
    Image image;
};

// A box anchored at a location of the Axes or of another box (AnchoredOffsetbox; AnchoredText with a text)
class AnchoredOffsetbox : public OffsetBox {
public:
    AnchoredOffsetbox(const rc::Params& rc, int loc, bool frameon, double fontsize);
    transforms::Bbox bbox(Renderer& renderer) override;
    std::array<double, 2> offset(const transforms::Bbox& box, Renderer& renderer) override;
    void draw(Renderer& renderer) override;
    void setChild(OffsetBox& child) { children_ = {&child}; }  // set_child
    void place(Axes* ax, Figure& f) override;
    double fontsize() const { return text ? text->text.font.size : fontsize_; }  // prop.get_size_in_points()
    int loc;
    double pad = 0.4;
    std::array<double, 2> borderpad{0.5, 0.5};
    std::optional<std::array<double, 4>> anchor;  // bbox_to_anchor: x, y, width, height
    transforms::TransformPtr anchorTransform;     // bbox_transform
    std::unique_ptr<FancyBboxPatch> patch;
    std::unique_ptr<TextArea> text;  // txt, of an AnchoredText

private:
    OffsetBox& child() const { return static_cast<OffsetBox&>(*children_[0]); }
    double fontsize_;
};

// A box placed as an annotation is, in a frame, with an arrow to the annotated point
class AnnotationBbox : public Artist, public AnnotationBase {
public:
    AnnotationBbox(const rc::Params& rc, OffsetBox& box, std::array<double, 2> xy, std::array<double, 2> xybox, AnnotationCoords xycoords,
                   AnnotationCoords boxcoords, std::optional<bool> clip, bool frameon, double pad, double fontsize);
    void draw(Renderer& renderer) override;
    transforms::Bbox windowExtent(Renderer& renderer);  // get_window_extent, get_tightbbox
    // the arrow, its relpos, and what arrowprops said of its mutation_scale and patchA; `placed` false for an empty
    // arrowprops, whose arrow is never moved
    void setArrow(std::unique_ptr<FancyArrowPatch> arrow, std::array<double, 2> relpos, std::optional<double> mutationScale, bool patchAGiven, bool placed);
    FancyArrowPatch* arrow() { return arrow_.get(); }
    void place(Axes* ax, Figure& f) { noteAxes_ = ax, noteFigure_ = &f; }
    bool needsAxes() const;  // a point or a check of it in the coordinates of an Axes
    OffsetBox& box() { return box_; }
    std::array<double, 2> alignment{0.5, 0.5};  // box_alignment
    double fontsize;                            // in points
    std::unique_ptr<FancyBboxPatch> patch;

private:
    double fontPoints() const override { return fontsize; }
    void updatePositions(Renderer& renderer);  // update_positions
    OffsetBox& box_;
    std::array<double, 2> xybox_;
    AnnotationCoords boxcoords_;
    std::unique_ptr<FancyArrowPatch> arrow_;
    std::array<double, 2> relpos_{0.5, 0.5};
    std::optional<double> arrowScale_;
    bool patchAGiven_ = false, arrowPlaced_ = false;
};

}  // namespace calculate_plot::engine
