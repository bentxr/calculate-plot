// Derived from Matplotlib 3.11.2: lib/matplotlib/patheffects.py, lib/matplotlib/backend_bases.py (RendererBase's
// draw_markers, draw_path_collection and _draw_text_as_path).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "engine/artist.hpp"
#include "engine/renderer.hpp"

#include <array>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

// One path to draw, as RendererBase.draw_path takes it. `faceArray`: the face is a NumPy array (a collection's row),
// which Python cannot ask for its truth value.
struct EffectPath {
    const GC& gc;
    const Path& path;
    transforms::Matrix affine;
    const std::optional<std::vector<double>>& face;
    bool faceArray = false;
};

// AbstractPathEffect, and Normal, which draws the path as it is.
class PathEffect {
public:
    virtual ~PathEffect() = default;
    // draw_path; the with... classes draw the path as it is after the effect
    void drawPath(Renderer& renderer, const EffectPath& p) const;

    std::array<double, 2> offset{0, 0};  // in points
    bool withNormal = false;
    // the keywords left over: what _update_gc sets on the copy of the graphics context, in order ("dashes" first)
    std::vector<std::function<void(GC&)>> updates;

protected:
    virtual void effect(Renderer& renderer, const EffectPath& p) const;
    transforms::Matrix shifted(Renderer& renderer, const transforms::Matrix& affine) const;  // affine + _offset_transform
    void updateGc(GC& gc) const;
};

class Stroke : public PathEffect {
protected:
    void effect(Renderer& renderer, const EffectPath& p) const override;
};

class SimplePatchShadow : public PathEffect {
public:
    std::optional<colors::Rgba> face;  // shadow_rgbFace; None: the path's own, times rho
    bool faceAlphaInt = false;
    double alpha = 0.3, rho = 0.3;

protected:
    void effect(Renderer& renderer, const EffectPath& p) const override;
};

class SimpleLineShadow : public PathEffect {
public:
    std::optional<colors::Rgba> color = colors::Rgba{0, 0, 0, 1};  // shadow_color; None: the path's own, times rho
    std::optional<double> alpha = 0.3;
    double rho = 0.3;

protected:
    void effect(Renderer& renderer, const EffectPath& p) const override;
};

// The path drawn as a PathPatch with a look of its own. (Its patch keeps the first clip path it meets, as matplotlib's.)
class PathPatchEffect : public PathEffect {
public:
    explicit PathPatchEffect(std::unique_ptr<PathPatch> patch) : patch_(std::move(patch)) {}

protected:
    void effect(Renderer& renderer, const EffectPath& p) const override;

private:
    std::unique_ptr<PathPatch> patch_;
};

class TickedStroke : public PathEffect {
public:
    double spacing = 10.0, angle = 45.0, length = 1.4142135623730951;

protected:
    void effect(Renderer& renderer, const EffectPath& p) const override;
};

// PathEffectRenderer: hands every path to the effects, which draw on the renderer it stands before. Markers,
// collections and texts become paths, one by one.
class PathEffectRenderer : public Renderer {
public:
    PathEffectRenderer(PathEffects effects, Renderer& renderer) : effects_(std::move(effects)), renderer_(renderer) {}

    double dpi() const override { return renderer_.dpi(); }
    double width() const override { return renderer_.width(); }
    double height() const override { return renderer_.height(); }
    const rc::Params& rc() const override { return renderer_.rc(); }
    const std::string& locale() const override { return renderer_.locale(); }
    bool flipy() const override { return renderer_.flipy(); }
    text::FontCache& fontCache() override { return renderer_.fontCache(); }
    void unsupported(const std::string& what) override { renderer_.unsupported(what); }
    void openGroup(const std::string& s, const std::optional<std::string>& gid) override { renderer_.openGroup(s, gid); }
    void closeGroup(const std::string& s) override { renderer_.closeGroup(s); }
    TextMetrics textWidthHeightDescent(const std::string& s, const FontSpec& font, bool ismath) override {
        return renderer_.textWidthHeightDescent(s, font, ismath);
    }

    void drawPath(const GC& gc, const Path& path, const transforms::Matrix& affine,
                  const std::optional<std::vector<double>>& face) override;
    void drawMarkers(const GC& gc, const Path& markerPath, const transforms::Matrix& markerTrans, const Path& path,
                     const transforms::Matrix& trans, const std::optional<std::vector<double>>& face) override;
    void drawPathCollection(const GC& gc, const PathCollectionArgs& args) override;
    void drawText(const GC& gc, double x, double y, const std::string& s, const FontSpec& font, double angle, bool ismath,
                  const TextOptions& mtext) override;
    void drawImage(const GC&, double, double, const RgbaImage&, const std::optional<transforms::Matrix>&) override {
        renderer_.unsupported("path effects of an image are not supported");  // (no artist with effects draws one)
    }
    void drawGouraudTriangles(const GC&, const std::vector<std::array<std::array<double, 2>, 3>>&,
                              const std::vector<std::array<std::array<double, 4>, 3>>&, const transforms::Matrix&) override {
        renderer_.unsupported("path effects of shaded triangles are not supported");  // (nor these)
    }

private:
    PathEffects effects_;
    Renderer& renderer_;
};

// What an artist draws on: the renderer, or one with the artist's path effects before it, kept in `made`.
inline Renderer& throughEffects(const PathEffects& effects, Renderer& renderer, std::optional<PathEffectRenderer>& made) {
    return effects.empty() ? renderer : made.emplace(effects, renderer);
}

}  // namespace calculate_plot::engine
