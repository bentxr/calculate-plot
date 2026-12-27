// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/mplot3d/art3d.py (Text3D, Line3D, Path3DCollection, _zalpha,
// Line3DCollection, Poly3DCollection, Patch3D, PathPatch3D, Collection3D, _generate_normals, _shade_colors, _all_points_on_plane).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colors.hpp"
#include "engine/proj3d.hpp"

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::engine {

class Artist;
class Collection;
class Axes3DState;

// What an artist of an Axes3D has besides those of any Axes: its place in space
class Artist3D {
public:
    virtual ~Artist3D() = default;
    // Puts the artist on the pane of the view that `axes` has now. The depth that orders it among the others (do_3d_projection's,
    // of a collection or a patch; the largest is drawn first)
    virtual double project(Artist& artist, Axes3DState& axes) = 0;
    // Of a collection that is being drawn: its colours as the depth makes them (get_facecolor, get_edgecolor)
    virtual void shade(const Artist&, std::vector<colors::Rgba>* faces, std::vector<colors::Rgba>* edges) const { (void)faces, (void)edges; }
    // Of a collection whose items are drawn from the farthest: which of those it was given each drawn one is
    virtual const std::vector<std::size_t>* drawnOrder() const { return nullptr; }
    bool clipToLimits = false;  // axlim_clip
};

// juggle_axes: the coordinates in the plane across `direction`, in x, y and z
proj3d::Vec3 juggled(double x, double y, double z, const std::string& direction);

class Text3D : public Artist3D {
public:
    Text3D(const proj3d::Vec3& place, const proj3d::Vec3& along) : at(place), direction(along) {}
    double project(Artist& artist, Axes3DState& axes) override;
    proj3d::Vec3 at, direction;
};

class Line3D : public Artist3D {
public:
    explicit Line3D(std::vector<proj3d::Vec3> places) : points(std::move(places)) {}
    double project(Artist& artist, Axes3DState& axes) override;
    std::vector<proj3d::Vec3> points;
    bool ofLists = false;  // its coordinates are lists, not arrays: matplotlib cannot mask them
};

// Path3DCollection: markers at points
class Markers3D : public Artist3D {
public:
    Markers3D(std::vector<proj3d::Vec3> places, bool shade, double least) : points(std::move(places)), shaded(shade), leastAlpha(least) {}
    double project(Artist& artist, Axes3DState& axes) override;
    void shade(const Artist& artist, std::vector<colors::Rgba>* faces, std::vector<colors::Rgba>* edges) const override;
    const std::vector<std::size_t>* drawnOrder() const override { return &order_; }
    std::vector<proj3d::Vec3> points;
    bool shaded;        // depthshade
    double leastAlpha;  // depthshade_minalpha

private:
    void shadeOne(const Artist& artist, std::vector<colors::Rgba>* colors) const;
    // sizes and widths in the order of the points, and as they were last left in the collection, from the farthest: others there
    // were set since
    struct Ordered {
        std::vector<double> given, left;
        const std::vector<double>& ordered(const std::vector<double>& now, const std::vector<std::size_t>& order);
    };
    Ordered sizes_, widths_;
    bool projected_ = false;
    std::vector<std::size_t> order_;  // _z_markers_idx
    std::vector<double> depths_;      // _vzs
    double scale_ = 0;                // _data_scale
};

using Points3D = std::vector<std::vector<proj3d::Vec3>>;  // of lines or of faces

// Line3DCollection
class Segments3D : public Artist3D {
public:
    explicit Segments3D(Points3D of) : lines(std::move(of)) {}
    double project(Artist& artist, Axes3DState& axes) override;
    Points3D lines;
};

// Poly3DCollection: polygons drawn from the farthest
class Faces3D : public Artist3D {
public:
    enum class Depth { Average, Min, Max };
    std::optional<double> sortPlace;  // _sort_zpos: the depth of all of it is that of this height
    Faces3D(Points3D of, Depth by) : faces(std::move(of)), depth(by) {}
    double project(Artist& artist, Axes3DState& axes) override;
    void shade(const Artist& artist, std::vector<colors::Rgba>* faceColors, std::vector<colors::Rgba>* edgeColors) const override;
    const std::vector<std::size_t>* drawnOrder() const override { return &order_; }
    Points3D faces;
    Depth depth;  // zsort
    bool closed = true;
    bool withCodes = false;  // the last vertex of each closes it (_codes3d)

private:
    std::vector<std::size_t> order_;
};

// Patch3D and PathPatch3D: a path at points, with its codes or as straight lines
class Outline3D : public Artist3D {
public:
    Outline3D(std::vector<proj3d::Vec3> at, std::shared_ptr<const std::vector<unsigned char>> how) : points(std::move(at)), codes(std::move(how)) {}
    double project(Artist& artist, Axes3DState& axes) override;
    std::vector<proj3d::Vec3> points;
    std::shared_ptr<const std::vector<unsigned char>> codes;
};

// Collection3D: the paths of a collection of the plane, each at its height
class Paths3D : public Artist3D {
public:
    // zs: a height for each path, or one for all
    Paths3D(const Collection& c, const std::vector<double>& zs, const std::string& direction);
    double project(Artist& artist, Axes3DState& axes) override;
    Points3D places;
    std::vector<std::shared_ptr<const std::vector<unsigned char>>> codes;
};

// _generate_normals and _shade_colors: the colours of polygons lit from `direction`; false: not a colour for each
std::vector<proj3d::Vec3> faceNormals(const Points3D& faces);
bool shadeFaces(std::vector<colors::Rgba>* colors, const std::vector<proj3d::Vec3>& normals, const std::array<double, 3>& direction);
bool onOnePlane(std::vector<proj3d::Vec3> points, double atol);  // _all_points_on_plane

}  // namespace calculate_plot::engine
