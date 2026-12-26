// Derived from Matplotlib 3.11.2: lib/matplotlib/colorbar.py (Colorbar, _ColorbarAxesLocator, _ColorbarSpine,
// make_axes, make_axes_gridspec) and lib/matplotlib/figure.py (Figure.colorbar).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "colors/colormap.hpp"
#include "colors/norms.hpp"
#include "engine/artist.hpp"
#include "engine/tickers.hpp"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class ContourSet;
class Figure;

// What a colorbar reads of its mappable (an image, a mesh, a scatter, a contour set): its colormap and norm (the
// same objects: the colorbar sets the norm's limits), the data the norm scales to (get_array), and its alpha as a
// number. A contour set gives the colorbar its boundaries, values, extension and ticks too.
struct Mappable {
    Artist* artist = nullptr;
    const ContourSet* contour = nullptr;
    Axes* axes = nullptr;
    const colors::Colormap* cmap = nullptr;
    std::shared_ptr<colors::Norm> norm;
    std::optional<colors::MaskedArray> array;
    std::optional<double> alpha;
};

// cm.ScalarMappable: a colormap and a norm, and maybe data, that no Axes draws
struct ScalarMappable : Artist {
    ScalarMappable(const rc::Params& rc, colors::Colormap map) : Artist(rc), cmap(std::move(map)) {}
    void draw(Renderer&) override {}
    colors::Colormap cmap;
    std::shared_ptr<colors::Norm> norm;
    std::optional<colors::MaskedArray> array;
};

// Figure.colorbar's keywords (the Colorbar's and make_axes')
struct ColorbarOptions {
    std::optional<std::string> location, orientation, extend;
    std::string ticklocation = "auto", spacing = "uniform", label;
    bool extendrect = false, drawedges = false;
    bool extendfracAuto = false;                       // extendfrac='auto'
    std::optional<std::array<double, 2>> extendfrac;  // a number (twice) or a pair
    std::optional<std::vector<double>> ticks, boundaries, values;
    bool integerTicks = false;                          // ticks: a list of integers
    std::shared_ptr<TickLocator> locator;               // ticks: a Locator
    std::optional<std::string> format;  // a FormatStrFormatter or StrMethodFormatter string
    std::optional<std::shared_ptr<TickFormatter>> formatter;  // format: a Formatter (none: NullFormatter)
    double fraction = 0.15, shrink = 1.0, aspect = 20;
    std::optional<double> pad;
    std::optional<std::array<double, 2>> anchor, panchor;
    bool panchorFalse = false;  // panchor=False: the parents keep their anchor
};

// A colorbar made, which follows its mappable (the 'changed' callback connected to update_normal)
class LiveColorbar {
public:
    virtual ~LiveColorbar() = default;
    virtual const Mappable& mappable() const = 0;
    virtual void setAlpha(std::optional<double> alpha) = 0;  // set_alpha(mappable.get_alpha()), before update
    // update_normal: drawn again with the mappable's colormap and limits as they are now. It may set the norm's limits.
    virtual bool update(std::string* error) = 0;
    // What its methods and attributes work with
    virtual Axes& axes() = 0;
    virtual bool vertical() const = 0;
    virtual Artist* outline() = 0;
    virtual Artist* dividers() = 0;
    virtual const std::vector<Artist*>& solids() const = 0;  // one mesh, or the patches of a hatched contour set
    virtual const std::vector<Artist*>& lines() const = 0;
    virtual void keepLocator(bool major) = 0;  // _locator / _minorlocator: the long axis' as it is now, which a drawing again sets
    virtual bool minorticksOn(std::string* error) = 0;
    virtual bool updateTicks(std::string* error) = 0;
    // add_lines(levels, colors, linewidths, erase): one colour and one width, or one of each level; and of a contour set
    virtual bool addLines(const std::vector<double>& levels, std::vector<colors::Spec> colours, std::vector<double> widths, bool erase,
                          std::string* error) = 0;
    virtual bool addLines(const ContourSet& cs, bool erase, std::string* error) = 0;
};

// Figure.colorbar(mappable, cax=None, ax=None, use_gridspec=True, **kwargs): the colorbar's Axes made beside the
// parents (make_axes_gridspec for one subplot, else make_axes), then the colorbar drawn in it and given to `made`. False and why.
bool makeColorbar(Figure& fig, const Mappable& mappable, Axes* cax, const std::vector<Axes*>& parents, bool useGridspec,
                  const ColorbarOptions& options, std::unique_ptr<LiveColorbar>* made, std::string* error);

}  // namespace calculate_plot::engine
