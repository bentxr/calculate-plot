// Derived from Matplotlib 3.11.2: lib/matplotlib/backend_bases.py (the RendererBase interface).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/gc.hpp"
#include "engine/path.hpp"
#include "text/font_manager.hpp"
#include "text/language.hpp"
#include "transforms/transforms.hpp"

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::rc { class Params; }
namespace calculate_plot::text { class FontCache; }

namespace calculate_plot::engine {

class Artist;

// The fonts of a text as the font manager found them (file names in the font directory, the
// fallback chain in order) and its size in points: what RendererAgg takes from FontProperties.
struct FontSpec {
    std::vector<std::string> files;
    double size = 10.0;
    text::FontProperties props;  // for mathtext, which finds its own fonts
};

// What draw_text takes from the Text artist when the text has one line (mtext).
struct TextOptions {
    std::optional<std::vector<std::string>> features;
    std::optional<text::Language> language;
    // where the text is anchored, in pixels, and how: what an SVG that keeps its texts as text writes
    struct Anchor {
        double x = 0, y = 0;
        std::string horizontal, rotationMode;
    };
    std::optional<Anchor> anchor;
};

// get_text_width_height_descent, in pixels.
struct TextMetrics {
    double width = 0, height = 0, descent = 0;
};

// The arguments of draw_path_collection (offset_position is always "screen").
struct PathCollectionArgs {
    transforms::Matrix master;
    std::vector<Path> paths;
    std::vector<transforms::Matrix> transforms;  // each with the row 0 0 1 below
    std::vector<std::array<double, 2>> offsets;
    transforms::Matrix offsetTrans;
    std::vector<std::array<double, 4>> facecolors, edgecolors, hatchcolors;
    std::vector<double> linewidths;
    std::vector<std::pair<double, std::optional<std::vector<double>>>> dashes;
    std::vector<bool> antialiaseds;
    std::vector<std::optional<std::string>> urls;
};

// An image to draw: RGBA bytes, row by row from the top (what draw_image takes, already resampled).
struct RgbaImage {
    int width = 0, height = 0;
    std::vector<unsigned char> rgba;
};

// What artists draw with: matplotlib's RendererBase methods.
class Renderer {
public:
    virtual ~Renderer() = default;
    virtual double dpi() const = 0;
    virtual double width() const = 0;   // the canvas, in pixels
    virtual double height() const = 0;
    virtual const rc::Params& rc() const = 0;
    virtual const std::string& locale() const = 0;  // the language a text is shaped for when it names none

    virtual void openGroup(const std::string& s, const std::optional<std::string>& gid) { (void)s, (void)gid; }
    virtual void closeGroup(const std::string& s) { (void)s; }
    virtual void drawPath(const GC& gc, const Path& path, const transforms::Matrix& affine,
                          const std::optional<std::vector<double>>& face) = 0;

    virtual void drawMarkers(const GC& gc, const Path& markerPath, const transforms::Matrix& markerTrans,
                             const Path& path, const transforms::Matrix& trans,
                             const std::optional<std::vector<double>>& face) = 0;
    virtual void drawPathCollection(const GC& gc, const PathCollectionArgs& args) = 0;
    // x, y: the text's origin in pixels from the top-left (flipy); angle in degrees.
    virtual void drawText(const GC& gc, double x, double y, const std::string& s, const FontSpec& font, double angle,
                          bool ismath, const TextOptions& mtext) = 0;
    // draw_quad_mesh(gc, master_transform, mesh_width, mesh_height, coordinates, offsets, offsetTrans,
    // facecolors, antialiased, edgecolors): RendererBase draws the quadrilaterals as a path collection
    virtual void drawQuadMesh(const GC& gc, const transforms::Matrix& master, int meshWidth, int meshHeight,
                              const std::vector<std::array<double, 2>>& coordinates,
                              const std::vector<std::array<double, 2>>& offsets, const transforms::Matrix& offsetTrans,
                              const std::vector<std::array<double, 4>>& facecolors, bool antialiased,
                              const std::vector<std::array<double, 4>>& edgecolors);
    // draw_gouraud_triangles(gc, triangles, colors, transform)
    virtual void drawGouraudTriangles(const GC& gc, const std::vector<std::array<std::array<double, 2>, 3>>& triangles,
                                      const std::vector<std::array<std::array<double, 4>, 3>>& colors,
                                      const transforms::Matrix& transform) = 0;
    // option_image_nocomposite: images drawn one by one (Agg) rather than put together first (SVG)
    virtual bool optionImageNocomposite() const { return true; }
    virtual double imageMagnification() const { return 1.0; }  // get_image_magnification
    // renderer.dpi as an artist reads it: the SVG backend's MixedModeRenderer keeps the dpi of the save, while
    // the figure (and dpi()) are at 72
    virtual double mixedModeDpi() const { return dpi(); }
    virtual bool optionScaleImage() const { return false; }      // option_scale_image: draw_image takes a transform
    // draw_image(gc, x, y, im, transform): x, y the lower left corner in pixels from the bottom; a transform
    // (the SVG renderer's option_scale_image) maps the unit square of the image
    virtual void drawImage(const GC& gc, double x, double y, const RgbaImage& im,
                           const std::optional<transforms::Matrix>& transform) = 0;
    virtual TextMetrics textWidthHeightDescent(const std::string& s, const FontSpec& font, bool ismath) = 0;
    virtual bool flipy() const { return true; }
    // The fonts the renderer opened (matplotlib's get_font cache), for the font metrics of layouts.
    virtual text::FontCache& fontCache() = 0;
    // An artist met something calculate-plot cannot draw yet; the drawing reports it.
    virtual void unsupported(const std::string& what) = 0;

    GC newGc() const { return GC(rc()); }
    // MixedModeRenderer's start_rasterizing / stop_rasterizing (the SVG backend): a rasterized artist drawn by Agg
    // and placed as an image. Unset where rasterizing changes nothing (Agg draws the artist as any other).
    std::function<void(const std::vector<Artist*>&)> rasterize;
    // allow_rasterization: a rasterized artist waits with those before it, which share one image; any other artist
    // first ends the rasterizing
    void drawArtist(Artist& artist, bool rasterized);
    void stopRasterizing();
    bool rasterizing() const { return !waiting_.empty(); }
    // close_group of an artist whose last child may have been rasterized: it goes to the raster renderer then, which
    // has no groups, and the group stays open
    void closeGroupAfterChildren(const std::string& name) {
        if (!rasterizing()) closeGroup(name);
    }
    double pointsToPixels(double points) const { return points * dpi() / 72; }

private:
    std::vector<Artist*> waiting_;  // the rasterized artists since the last start_rasterizing
};

}  // namespace calculate_plot::engine
