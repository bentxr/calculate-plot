// Derived from Matplotlib 3.11.2: lib/matplotlib/collections.py (Collection and its
// subclasses).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colormap.hpp"
#include "engine/artist.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Figure;

// A colour argument of a collection: None (the default), 'none', 'face', or colours.
struct ColorArg {
    enum Kind { Default, None, Face, Colors } kind = Default;
    std::vector<colors::Spec> colors;
    static ColorArg of(colors::Spec c);
};

// What a kind of collection uses when given nothing (the _get_default_* methods, _edge_default).
struct CollectionDefaults {
    std::string facecolorKey = "patch.facecolor";  // empty: 'none'
    std::string edgecolorKey = "patch.edgecolor";
    bool edgeDefault = false;  // _edge_default: an edge even without force_edgecolor
    std::string linewidthKey = "patch.linewidth";
    std::string antialiasedKey = "patch.antialiased";
    double zorder = 1;
};

class Collection : public Artist {
public:
    explicit Collection(const rc::Params& rc, CollectionDefaults defaults = {});

    void setFacecolor(const ColorArg& c);
    void setEdgecolor(const ColorArg& c);
    void setHatchcolor(const ColorArg& c);  // (Default: rc hatch.color; update_from does not copy it yet)
    void setGapcolor(std::optional<std::vector<colors::Spec>> c) { gapcolor_ = std::move(c); }  // LineCollection.set_gapcolor
    void setLinewidths(std::vector<double> lw);  // empty: the default (patch.linewidth)
    void setAntialiaseds(std::vector<bool> aa) { antialiaseds_ = std::move(aa); }  // set_antialiased
    // set_linestyle: named styles ('solid', 'dashed', 'dashdot', 'dotted' or their symbols)
    bool setLinestyles(const std::vector<std::string>& styles);
    using Dashes = std::pair<double, std::optional<std::vector<double>>>;
    static std::optional<Dashes> namedDashes(const std::string& style, const rc::Params& rc);  // none for a name that is not one
    void setDashPatterns(std::vector<Dashes> patterns);  // the same, of mlines._get_dash_patterns' result
    void setAlpha(std::optional<double> a);       // _set_alpha_for_array with a scalar
    // update_scalarmappable now, not when it is drawn
    void mapNow() { std::string later; updateScalarMappable(&later); }
    void setAlphas(std::vector<double> a);        // and with an array: one for each element
    bool alphaOfFaces = false;                    // set_alpha changes the faces' colours alone (Poly3DCollection's)
    std::vector<double> alphas;                   // (none: `alpha` is for all)
    void draw(Renderer& renderer) override;
    // get_datalim: the box of the data (offsets through the offset transform) and its minpos.
    struct DataLim {
        std::array<double, 4> points;
        std::array<double, 2> minpos;
    };
    virtual DataLim dataLim(const transforms::TransformPtr& transData) const;
    // _CollectionWithSizes.set_sizes: areas in points squared that scale the paths (made again for the figure's dpi
    // when it is drawn); none: the paths as they are
    void setSizes(const std::vector<double>& sizes, double dpi = 72.0);
    const std::vector<double>& sizes() const { return sizes_; }
    void setExactLinewidths(std::vector<double> widths) { linewidths_ = std::move(widths); }  // (_linewidths, and nothing with them)
    // Collection.update_from: colours (originals, resolved, mapped), widths, styles and the Artist part
    void updateFrom(const Collection& other);
    const std::vector<double>& linewidths() const { return linewidths_; }
    // get_linestyle: (offset, on-off sequence) of each line style, scaled by the widths
    const std::vector<std::pair<double, std::optional<std::vector<double>>>>& linestyles() const { return linestyles_; }
    // _us_linestyles: (offset, on-off sequence) of each line style, before the widths scale them
    const std::vector<std::pair<double, std::optional<std::vector<double>>>>& unscaledLinestyles() const { return unscaledLinestyles_; }


    std::vector<Path> paths;
    std::vector<transforms::Matrix> transforms;  // get_transforms()
    std::vector<std::array<double, 2>> offsets;
    // no offsets were given: one at the origin is drawn with, which the data limits do not count
    bool noOffsets = false;
    void withoutOffsets() { offsets = {{0.0, 0.0}}, noOffsets = true; }
    void setOffsets(std::vector<std::array<double, 2>> xy) { offsets = std::move(xy), noOffsets = maskedOffsets = false; }
    bool maskedOffsets = false;  // the offsets are a masked array, as scatter's are
    const Axes* axes = nullptr;  // the Axes it was added to
    transforms::TransformPtr offsetTransform;
    const Figure* figure = nullptr;
    std::string groupName = "Collection";

    // ScalarMappable: the values mapped through the norm and the colormap (set_array)
    std::optional<colors::MaskedArray> array;
    std::shared_ptr<colors::Norm> norm = std::make_shared<colors::Norm>();  // (shared when a norm object is given)
    std::optional<colors::Colormap> cmap;
    // set_array of RGB(A) data (a QuadMesh's): the colours of the cells, 3 or 4 channels, as _pass_image_data
    // takes them (floats in [0, 1], or uint8)
    std::vector<colors::Rgba> rgbData;
    int rgbChannels = 0;
    bool rgbBytes = false;

    virtual std::vector<colors::Rgba> facecolors() const { return facecolors_; }  // get_facecolor
    virtual std::vector<colors::Rgba> edgecolors() const;  // get_edgecolor: the face colours for 'face'
    std::vector<colors::Rgba> hatchcolors() const;  // get_hatchcolor
    // set_hatch: the pattern, or None; an empty one draws no hatch (but is not None)
    std::optional<std::string> hatch;
    bool hatchNumpy = false;  // the pattern is a np.str_, as stackplot's are: an SVG hatch id prints it so
    double hatchLinewidth;  // rcParams["hatch.linewidth"] when made
    bool hatchLinewidthInt = false;
    std::vector<std::optional<std::string>> urls{std::nullopt};  // set_urls (the artist's own url is not drawn)
    std::optional<std::string> capstyle;  // set_capstyle: 'butt', 'projecting' or 'round'; unset: the GC's
    std::optional<std::string> joinstyle;  // set_joinstyle: 'miter', 'round' or 'bevel'; unset: the GC's

protected:
    virtual void beforeDraw();
    DataLim offsetsLim(const transforms::TransformPtr& transData) const;  // the box of the offsets, in data coordinates
    double sizeFactor_ = 1.0;  // _factor
    // false with the norm's error (raised at draw time)
    bool updateScalarMappable(std::string* error);
    const std::vector<colors::Rgba>& facecolorsResolved() const { return facecolors_; }
    const std::vector<bool>& antialiaseds() const { return antialiaseds_; }

private:
    void applyFacecolor();
    void applyEdgecolor();
    void applyHatchcolor();
    std::vector<colors::Rgba> toRgbaArray(const ColorArg& c) const;

    CollectionDefaults defaults_;
    bool sized_ = false;
    std::vector<double> sizes_;
    ColorArg originalFacecolor_, originalEdgecolor_, originalHatchcolor_;
    std::optional<std::vector<colors::Spec>> gapcolor_;  // (takes the alpha when drawn, as set_alpha sets it again)
    std::vector<colors::Rgba> hatchcolors_;
    bool hatchIsEdge_ = false;
    std::vector<colors::Rgba> facecolors_, edgecolors_;
    bool edgeIsFace_ = false;
    std::vector<double> linewidths_, unscaledLinewidths_;
    std::vector<std::pair<double, std::optional<std::vector<double>>>> linestyles_{{0.0, std::nullopt}};
    std::vector<std::pair<double, std::optional<std::vector<double>>>> unscaledLinestyles_{{0.0, std::nullopt}};
    void broadcastLinestyles();
    std::vector<bool> antialiaseds_;
};

// PolyCollection: closed polygons in the collection's transform (one offset at the origin).
class PolyCollection : public Collection {
public:
    PolyCollection(const rc::Params& rc, const std::vector<std::vector<std::array<double, 2>>>& verts, bool closed = true);
    void setVerts(const std::vector<std::vector<std::array<double, 2>>>& verts, bool closed = true);  // set_verts
};

// FillBetweenPolyCollection('x', t, f1, f2, where=): the regions between two curves.
class FillBetweenPolyCollection : public PolyCollection {
public:
    // `step`: "", "pre", "post" or "mid" (the regions drawn as steps); `yDirection`: t_direction 'y'
    // (fill_betweenx: t runs along y, and the points' columns are swapped); `interpolate`: the regions
    // start and end where the curves cross
    FillBetweenPolyCollection(const rc::Params& rc, const std::vector<double>& t, const std::vector<double>& f1,
                              const std::vector<double>& f2, const std::vector<bool>& where, const std::string& step = "",
                              bool yDirection = false, bool interpolate = false);
    DataLim dataLim(const transforms::TransformPtr& transData) const override;
    // set_data(t, f1, f2, where=)
    void setData(const std::vector<double>& t, const std::vector<double>& f1, const std::vector<double>& f2, const std::vector<bool>& where);

private:
    void makeBox(const std::vector<double>& t, const std::vector<double>& f1, const std::vector<double>& f2, const std::vector<bool>& where);
    std::string step_;
    bool yDirection_, interpolate_;
    static std::vector<std::vector<std::array<double, 2>>> makeVerts(const std::vector<double>& t,
                                                                     const std::vector<double>& f1,
                                                                     const std::vector<double>& f2,
                                                                     const std::vector<bool>& where,
                                                                     const std::string& step, bool yDirection,
                                                                     bool interpolate);
    DataLim bbox_;
};

// LineCollection: line segments (vlines, hlines, error bars).
class LineCollection : public Collection {
public:
    LineCollection(const rc::Params& rc, const std::vector<std::vector<std::array<double, 2>>>& segments);
    void setSegments(const std::vector<std::vector<std::array<double, 2>>>& segments);  // set_segments
    std::vector<std::vector<std::array<double, 2>>> segments() const;                   // get_segments
};

// EventCollection: a line across an axis at each position
class EventCollection : public LineCollection {
public:
    EventCollection(const rc::Params& rc, const std::vector<double>& positions, bool horizontal, double lineoffset, double linelength);
    std::vector<double> positions() const;
    void setPositions(std::vector<double> positions);  // sorted, NaN last
    void setHorizontal(bool horizontal);
    bool horizontal() const { return horizontal_; }
    void setLinelength(double length);
    void setLineoffset(double offset);

private:
    void setEnds(double offset, double length);
    bool horizontal_;
    double lineoffset_, linelength_;
};

// PathCollection: paths drawn at the offsets, scaled by sizes (areas in points²).
class PathCollection : public Collection {
public:
    PathCollection(const rc::Params& rc, std::vector<Path> paths, const std::vector<double>& sizes);
};

// RegularPolyCollection, StarPolygonCollection, AsteriskPolygonCollection: one shape of `sides` sides, at the offsets,
// of areas `sizes` in points squared
class RegularPolyCollection : public Collection {
public:
    enum class Shape { Polygon, Star, Asterisk };
    RegularPolyCollection(const rc::Params& rc, Shape shape, int sides, double rotation, const std::vector<double>& sizes);
    const Shape shape;
    const int sides;
    const double rotation;

protected:
    void beforeDraw() override;
};

// CircleCollection: circles of areas `sizes` in points squared
class CircleCollection : public Collection {
public:
    CircleCollection(const rc::Params& rc, const std::vector<double>& sizes);
};

// EllipseCollection: ellipses of the widths, heights and angles (degrees) in `units`
class EllipseCollection : public Collection {
public:
    EllipseCollection(const rc::Params& rc, std::string units);
    std::vector<double> widths, heights, angles;  // (as given)
    bool fits() const {  // the heights and the angles: one, or as many as there are widths
        return (heights.size() == 1 || heights.size() == widths.size()) && (angles.size() == 1 || angles.size() == widths.size());
    }
    bool needsAxes() const { return units_ != "inches" && units_ != "points" && units_ != "dots"; }

protected:
    void beforeDraw() override;

private:
    std::string units_;
};

// PatchCollection: the paths of patches, as their transforms had them when it was made
class PatchCollection : public Collection {
public:
    // match_original: the colours, widths, styles and antialiasing of the patches
    PatchCollection(const rc::Params& rc, const std::vector<const Patch*>& patches, bool matchOriginal);
    void setPatches(const std::vector<const Patch*>& patches);  // set_paths
};

class Line2D;

// ErrorbarContainer: what an errorbar call made (its data line if any, the cap lines, the
// collections of bars), which a legend lists under the call's label
// The containers a legend lists under their labels: errorbar's (ErrorbarContainer), or bar's (BarContainer:
// `bars` set; its entry is drawn from its first bar).
struct ErrorbarContainer {
    std::vector<Rectangle*> bars;  // BarContainer
    bool isBars = false;
    Line2D* dataLine = nullptr;
    std::vector<Line2D*> caplines;
    std::vector<Collection*> barlinecols;
    bool hasXerr = false, hasYerr = false;
    std::string label;
    bool removed = false;  // remove(): no longer one of the Axes' containers
    // BarContainer: the bars' values (heights; widths of horizontal bars) as bar converted them, whether
    // NumPy holds them as int64, the orientation, and where in Axes.containers their error bars are
    std::vector<double> datavalues;
    bool datavaluesInt = false, horizontal = false;
    std::optional<std::size_t> errorbar;
    // StemContainer: the marker line, the stem lines and the baseline
    bool isStem = false;
    Line2D* stemMarker = nullptr;
    Collection* stemLines = nullptr;
    Line2D* stemBaseline = nullptr;
};

// QuadMesh: an M x N grid of quadrilaterals from an (M + 1) x (N + 1) grid of corners (flat shading), or a
// grid of colours at the corners themselves (gouraud).
class QuadMesh : public Collection {
public:
    // `coordinates`: rows x cols points, row by row
    QuadMesh(const rc::Params& rc, int rows, int cols, std::vector<std::array<double, 2>> coordinates, bool gouraud,
             bool antialiased);
    void draw(Renderer& renderer) override;
    DataLim dataLim(const transforms::TransformPtr& transData) const override;

    // The rows and columns of values: one per cell, or per corner with gouraud shading
    std::size_t cells() const { return std::size_t(rows_ - 1) * std::size_t(cols_ - 1); }
    // get_paths: the four corners of each cell, row by row
    std::vector<Path> cellPaths() const;
    std::pair<int, int> valuesShape() const { return gouraud_ ? std::make_pair(rows_, cols_) : std::make_pair(rows_ - 1, cols_ - 1); }
    // the coordinates are a masked array (pcolormesh's X and Y): where a log or a logit scale has no place for one,
    // NumPy masks it and leaves 1.0 under the mask, and matplotlib draws what is under it
    bool maskedCoordinates = false;

private:
    int rows_, cols_;
    std::vector<std::array<double, 2>> coordinates_;
    bool gouraud_, antialiased_;
};

// TriMesh(triangulation): the triangles of a triangulation drawn with Gouraud shading, each corner the colour its
// point's value maps to (tripcolor's shading='gouraud')
class TriMesh : public Collection {
public:
    // the unmasked triangles: their corners and the points they are
    TriMesh(const rc::Params& rc, std::vector<std::array<std::array<double, 2>, 3>> corners, std::vector<std::array<int, 3>> points);
    void draw(Renderer& renderer) override;

private:
    std::vector<std::array<std::array<double, 2>, 3>> corners_;
    std::vector<std::array<int, 3>> points_;
};

// PolyQuadMesh (pcolor): each cell of the grid a polygon of the PolyCollection, but for those with a masked
// corner or value; the colours shown are those of the cells drawn.
class PolyQuadMesh : public PolyCollection {
public:
    // `coordinates`: rows x cols points, row by row (NaN: masked); `cellMasked`: the cells' values that are masked
    PolyQuadMesh(const rc::Params& rc, int rows, int cols, const std::vector<std::array<double, 2>>& coordinates,
                 const std::vector<bool>& cellMasked);
    std::vector<colors::Rgba> facecolors() const override;
    std::vector<colors::Rgba> edgecolors() const override;

private:
    static std::vector<std::vector<std::array<double, 2>>> cells(int rows, int cols, const std::vector<std::array<double, 2>>& c,
                                                                 const std::vector<bool>& unmasked);
    static std::vector<bool> unmaskedCells(int rows, int cols, const std::vector<std::array<double, 2>>& c,
                                           const std::vector<bool>& cellMasked);
    std::vector<bool> unmasked_;
};

}  // namespace calculate_plot::engine
