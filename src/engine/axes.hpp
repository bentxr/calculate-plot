// Derived from Matplotlib 3.11.2: lib/matplotlib/axes/_base.py (_AxesBase), lib/matplotlib/axis.py
// (Tick, XTick, YTick, Axis, XAxis, YAxis) and lib/matplotlib/spines.py (Spine).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "axes/dates.hpp"
#include "axes/log_ticker.hpp"
#include "axes/ticker.hpp"
#include "engine/artist.hpp"
#include "engine/collections.hpp"
#include "engine/gridspec.hpp"
#include "engine/lines.hpp"
#include "engine/axes3d.hpp"
#include "engine/axes_kind.hpp"
#include "engine/polar.hpp"
#include "engine/text.hpp"
#include "engine/tickers.hpp"
#include "rc/rc_params.hpp"

#include <array>
#include <functional>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::engine {

class Axes;
class Figure;

// A line along one side of the Axes (Spine.linear_spine), or an arc (Spine.arc_spine: a polar Axes' outer and
// inner circles). `name` is its key in Axes.spines, `type` its spine_type.
class Spine : public Patch {
public:
    Spine(const rc::Params& rc, Axes& axes, std::string type, std::string name = {});
    // Spine.arc_spine(axes, type, center, radius, theta1, theta2), drawn in transAxes until set otherwise
    Spine(const rc::Params& rc, Axes& axes, std::string name, std::string type, std::array<double, 2> center, double radius,
          double theta1, double theta2);
    Path path() const override { return path_; }
    transforms::TransformPtr patchTransform() const override;  // an arc's: scaled to its size, moved to its centre
    void draw(Renderer& renderer) override;
    // Spine.get_spine_transform, the position ('outward', 0) unless set
    transforms::TransformPtr spineTransform();
    // set_position((kind, amount)): 'outward' (points from the data area), 'axes' or 'data' (a coordinate)
    void setPosition(const std::string& kind, double amount);
    void setBounds(std::optional<double> low, std::optional<double> high);  // set_bounds: an end not given stays where it is
    // Spine.get_window_extent: the line's box, grown by the part of its axis' ticks outside or inside.
    transforms::Bbox windowExtent();

    const std::string name, type;
    class Axis* axis = nullptr;  // register_axis

private:
    void adjustLocation();
    Axes& axes_;
    Path path_;
    std::array<double, 2> boundsOrView();  // _get_bounds_or_viewLim
    std::optional<std::pair<std::string, double>> position_;
    std::optional<std::array<double, 2>> bounds_;
    bool arc_ = false;  // _patch_type 'arc'
    std::array<double, 2> center_{};
    double width_ = 0, height_ = 0;
};

// Tick._labelrotation: 'auto' (`turned`: the labels of a polar Axes follow the circle) or 'default', and an angle
struct LabelRotation {
    bool turned = false;
    double angle = 0;
};

// The visibility switches of a group of ticks (Axis._major_tick_kw).
struct TickSwitches {
    bool tick1On = true, tick2On = true, label1On = true, label2On = false;
    bool gridOn = false;
    // What Axis.grid's keywords have set on the grid lines so far (each call goes to the lines there
    // are, Tick._apply_params, and the new ticks copy the first): unset is what a tick starts with
    std::optional<colors::Spec> gridColor;
    std::optional<std::string> gridLinestyle;
    std::optional<double> gridLinewidth, gridAlpha;
    std::optional<PathEffects> gridPathEffects;
    // What set_tick_params has set (Tick.__init__'s keywords; unset: the rcParams)
    std::optional<double> size, width, pad, zorder, labelsize;
    std::optional<std::string> labelsizeName;  // where it was given as one ('large'): of the font.size at each use
    std::optional<LabelRotation> labelrotation;
    std::optional<std::string> tickdir, labelrotationMode;
    std::optional<colors::Spec> color, labelcolor;
    std::optional<std::vector<std::string>> labelfontfamily;
};

// set_tick_params' keywords as _translate_tick_params leaves them, each given or not
struct TickParams {
    std::optional<bool> tick1On, tick2On, label1On, label2On, gridOn;
    std::optional<double> size, width, pad, zorder, labelsize;
    std::optional<std::string> labelsizeName;  // where it was given as one ('large'): of the font.size at each use
    std::optional<LabelRotation> labelrotation;
    std::optional<std::string> tickdir, labelrotationMode;
    std::optional<colors::Spec> color, labelcolor;
    std::optional<std::vector<std::string>> labelfontfamily;
    std::optional<colors::Spec> gridColor;
    std::optional<std::string> gridLinestyle;
    std::optional<double> gridLinewidth, gridAlpha;
    std::optional<PathEffects> gridPathEffects;
    void mergeInto(TickSwitches* kw) const;  // _major_tick_kw.update(kwtrans)
};

// Tick: its two tick marks (markers), grid line and two labels at one location.
class Tick : public Artist {
public:
    Tick(const rc::Params& rc, Axes& axes, bool isX, bool major, const TickSwitches& switches);
    void updatePosition(double loc);
    void applySwitches(const TickSwitches& switches);
    void applyParams(const TickParams& params);  // Tick._apply_params
    void copyFrom(const Tick& first);            // Axis._copy_tick_props
    void draw(Renderer& renderer) override;
    double loc() const { return loc_; }
    double size() const { return size_; }
    const std::string& tickdir() const { return tickdir_; }

    Line2D tick1line, tick2line, gridline;
    Text label1, label2;
    LabelRotation labelrotation;
    bool isMajor;  // in Axis.majorTicks (or minorTicks)
    // a theta tick's label padding (ThetaTick's _text1_translate, _text2_translate), after the labels' transforms
    std::shared_ptr<transforms::ScaledTranslation> text1Translate, text2Translate;
    double basePad() const { return basePad_; }
    double padPoints() const { return pad(); }  // _pad
    void setPad(double points);                 // set_pad

private:
    double pad() const;  // the label pad: base pad plus the part of the tick outside the Axes
    void applyTickdir(const std::optional<std::string>& tickdir);  // _apply_tickdir: the direction and the markers
    void placeLabels();  // the labels' transforms (_get_text1_transform, _get_text2_transform) for the pad
    Axes& axes_;
    bool isX_;
    double loc_ = 0, size_, width_, basePad_;
    std::string tickdir_;
};

// A scale's options (set_xscale's keywords): symlog's base, linthresh, linscale and minor subs
struct AxisScaleOptions {
    double base = 10, linthresh = 2, linscale = 1;
    std::optional<std::vector<double>> subs;
    // logit's nonpositive ('mask' unless clip), one_half and use_overline; log's nonpositive ('clip' unless not)
    bool clip = false, useOverline = false, logClip = true;
    std::string oneHalf = "\\frac{1}{2}";
    // FuncScale's and FuncScaleLog's functions (the base is FuncScaleLog's): a figure file's, or the library's own
    std::shared_ptr<const support::PyLambda> forward, inverse;
    transforms::FuncTransform::Function forwardFn, inverseFn;
    // the FuncTransform of these functions
    std::shared_ptr<transforms::FuncTransform> funcTransform(bool inverted = false) const {
        if (forwardFn) return std::make_shared<transforms::FuncTransform>(inverted ? inverseFn : forwardFn, inverted ? forwardFn : inverseFn);
        return std::make_shared<transforms::FuncTransform>(inverted ? inverse : forward, inverted ? forward : inverse);
    }
};

struct AxisLines;  // engine/axis_artist.hpp

class Axis : public Artist {
public:
    Axis(const rc::Params& rc, Axes& axes, bool isX);
    void draw(Renderer& renderer) override;
    // get_view_interval: through Axes.viewLim, which first runs a pending autoscale
    std::array<double, 2> viewInterval() const;
    void setViewInterval(double vmin, double vmax);  // set_view_interval(..., ignore=True)
    // Axis._set_lim(v0, v1, emit=, auto=): `autoscale` unset keeps the autoscaling as it is; with
    // `emit` the Axes sharing this axis take the limits too.
    void setLim(double v0, double v1, std::optional<bool> autoscale, bool emit = true);
    void setTickSwitches(const TickSwitches& switches);  // tick_params on this axis' major ticks
    // set_tick_params(which='both', labelbottom=/labelleft= (first) or labeltop=/labelright=)
    void setLabelsOn(bool first, bool on);
    // The Axis the locators and formatters belong to: this one, or the one whose tickers it shares.
    Axis& tickerAxis() const;
    void setLabelText(const std::string& text, const std::string& loc);  // set_xlabel / set_ylabel
    std::vector<Tick*> updateTicks();  // Axis._update_ticks: the ticks to draw, labelled
    // reset_ticks: the first tick of each list is made again, with the rcParams of the moment; the others copy it
    void resetTicks();
    static std::vector<double> fixedLocatorValues(const std::vector<double>& locs, std::optional<int> nbins);
    std::array<double, 2> dataInterval() const;  // get_data_interval()
    std::optional<int> minorDivisions() const;    // rcParams["xtick.minor.ndivs"]; unset for 'auto'
    // The major formatter's format_data_short(value): the pointer's coordinate as the toolbar shows it; nothing
    // where matplotlib raises (ValueError, OverflowError) or for a formatter not ported.
    std::optional<std::string> formatDataShort(double value, const Axes* shownIn = nullptr) const;  // `shownIn`: whose pixels say how many digits
    // Axis._get_ticklabel_bboxes: the window extents of the visible first and second labels.
    std::pair<std::vector<transforms::Bbox>, std::vector<transforms::Bbox>> ticklabelBboxes(
        const std::vector<Tick*>& ticks, Renderer& renderer);
    std::string ticksPosition() const;  // get_ticks_position: top, bottom, left, right, default, unknown
    double tickSpace() const;             // get_tick_space: how many tick labels fit along the axis
    void setMinorTickSwitches(const TickSwitches& switches);  // tick_params(which='minor')
    // set_tick_params(which, reset, **kwargs) with the keywords translated
    void setTickParams(const std::string& which, bool reset, const TickParams& params);
    // set_ticks_position(position) and tick_top / tick_bottom / tick_left / tick_right (`tickSide`: labels
    // kept on when there were any); false and matplotlib's message for a position this axis has not
    bool setTicksPosition(const std::string& position, std::string* error);
    bool tickSide(const std::string& side, std::string* error);
    bool setLabelPosition(const std::string& position, std::string* error);   // set_label_position
    bool setOffsetPosition(const std::string& position, std::string* error);  // YAxis.set_offset_position
    bool isX() const { return isX_; }
    Axes& axes() const { return axes_; }
    // get_major_ticks(numticks) and get_minor_ticks: as many as there are locations unless a number is given
    std::vector<Tick*> ticks(bool major, std::optional<std::size_t> count = std::nullopt);
    void setLabelCoords(double x, double y, const transforms::TransformPtr& of);  // set_label_coords
    const TickSwitches& tickSwitches(bool major) const { return major ? majorTickKw_ : minorTickKw_; }
    // Axis.grid(visible, which, **line properties): None toggles; properties turn the grid on
    void grid(std::optional<bool> on, const std::string& which, const TickSwitches& style, bool styled);
    // Axis.get_tightbbox(renderer, for_layout_only=): the box of the tick labels, the label and the
    // offset text; nullopt when there is none.
    std::optional<transforms::Bbox> tightbbox(Renderer& renderer, bool forLayoutOnly);

    // The scale: "linear", "log" (base 10) or "symlog" (with its options). _set_scale sets the locators and
    // formatters.
    using ScaleOptions = AxisScaleOptions;
    void setScale(const std::string& name, const ScaleOptions& options = ScaleOptions());
    // The scale of the axis this one joins (Axes.sharex), with its locators and formatters
    void takeScale(const Axis& other);
    void takeTickers(const Axis& other);  // and with every locator and formatter set on it
    void takeLocator(const Axis& other, bool major);  // only its major or its minor locator
    const ScaleOptions& scaleOptions() const { return scaleOptions_; }
    const std::string& scale() const { return scale_; }
    bool logScale() const { return scale_ == "log" || scale_ == "functionlog"; }  // a LogScale (FuncScaleLog is one)
    transforms::TransformPtr scaleTransform() const;  // get_transform()
    double scaleForward(double v) const;               // the scale's transform of one value
    double scaleInverse(double v) const;
    double minpos() const;                             // get_minpos(): the smallest positive data
    double sharedMinpos() const;                       // the least get_minpos() of the Axes sharing the axis
    // The major locator's nonsingular and view_limits
    std::pair<double, double> locatorNonsingular(double v0, double v1);
    std::pair<double, double> locatorViewLimits(double v0, double v1);
    std::pair<double, double> baseViewLimits(double v0, double v1);  // the scale's own locator's (a radial axis' base)

    Text label, offsetText;
    axes::MaxNLocator locator = axes::MaxNLocator::autoLocator();
    axes::ScalarFormatter formatter;
    axes::LogLocator logLocator, logMinorLocator;
    axes::SymmetricalLogLocator symlogLocator, symlogMinorLocator;
    axes::LogitLocator logitLocator, logitMinorLocator;
    axes::LogitFormatter logitFormatter, logitMinorFormatter;
    // Date units (the DateConverter's axisinfo): AutoDateLocator and AutoDateFormatter as the major tickers
    // until a scale is set; `dateUnits` stays (the converter) once datetimes have come
    bool dateUnits = false, dateTickers = false;
    bool dateFormatterAlone = false;  // the date formatter came to an axis with a FixedLocator: its own locator is never asked for ticks
    axes::dates::AutoDateLocator dateLocator;
    axes::dates::AutoDateFormatter dateFormatter;
    void setDateUnits();  // update_units with datetimes: the first time, _update_axisinfo
    // Category units: the texts this axis and those sharing it have met (UnitData); the tickers that write them come
    // with the call that brought the first ones (`categoriesFresh`)
    std::shared_ptr<Categories> categories;
    bool categoriesFresh = false;
    void setCategoryTickers();  // _update_axisinfo of the StrCategoryConverter
    bool hasUnits() const { return dateUnits || categories; }
    std::optional<axes::AutoMinorLocator> minorLocator;  // of a linear scale, if rcParams["xtick.minor.visible"]
    axes::LogFormatterSciNotation logFormatter, logMinorFormatter;
    // NullFormatter() set as the major or the minor formatter: no labels, no offset text. The scale's
    // defaults replace it when the scale is set.
    bool nullMajorFormatter = false, nullMinorFormatter = false;
    // FormatStrFormatter(fmt) (fmt % x) or, with strFormatMethod, StrMethodFormatter(fmt) (fmt.format(x=, pos=)) as
    // the major formatter; no offset text
    std::optional<std::string> strFormat;
    bool strFormatMethod = false;
    // FixedLocator(locs) and FixedFormatter(seq) as the major locator and formatter (boxplot's
    // manage_ticks): every location, the i-th labelled seq[i] ('' past its end). The scale's defaults
    // replace them when the scale is set.
    std::optional<std::vector<double>> fixedLocs;
    std::optional<int> fixedNbins;  // FixedLocator(locs, nbins): every step-th location (the step whose smallest is least)
    std::optional<std::vector<double>> fixedMinorLocs;  // FixedLocator as the minor locator (a colorbar's, set_ticks')
    std::optional<std::vector<std::pair<double, std::string>>> minorDictLabels;  // set_ticks(labels=, minor=True)
    bool nullMinorLocator = false;  // NullLocator as the minor locator, whatever the scale (a colorbar's)
    // A Locator or a Formatter object in place of the ones above: they come first where they are set, and whatever sets
    // one of those takes them away
    std::shared_ptr<TickLocator> majorLocatorObject, minorLocatorObject;
    std::shared_ptr<TickFormatter> majorFormatterObject, minorFormatterObject;
    bool fixedIntegers = false;  // fixedLocs are an array of integers
    const TickLocator* fixedFrom = nullptr;  // the FixedLocator object fixedLocs come from
    // set_major_locator, set_minor_locator, set_major_formatter, set_minor_formatter; no formatter: NullFormatter()
    void setLocator(bool major, const std::shared_ptr<TickLocator>& given);
    void setFormatter(bool major, const std::shared_ptr<TickFormatter>& given);
    void clearMajorLocator();
    void clearMinorLocator();
    void clearFormatter(bool major);
    // get_major_locator() and get_major_formatter() (minor: likewise): the object, made to stand for the scale's own
    // one where there is none; null for those that have no object yet
    std::shared_ptr<TickLocator> locatorObject(bool major);
    std::shared_ptr<TickFormatter> formatterObject(bool major);
    std::optional<std::vector<std::string>> fixedLabels, fixedMinorLabels;
    // set_ticklabels(labels) with a FixedLocator: a FuncFormatter of {location: label} ('' elsewhere)
    std::optional<std::vector<std::pair<double, std::string>>> dictLabels;
    // Axis.set_ticks(ticks, labels=None): a FixedLocator (the view widened to the ticks, on every axis
    // sharing this one), and with labels their formatter (none: NullFormatter); false and why if the
    // labels do not match the ticks
    // Axis.set_ticks(ticks, labels, minor=): the FixedLocator (major or minor), and with labels the formatter of a
    // dict of them (NullFormatter for none)
    bool setTicks(const std::vector<double>& ticks, const std::optional<std::vector<std::string>>& labels, std::string* error,
                  bool minor = false);
    // set_ticklabels(labels, minor=): NullFormatter for none, with a FixedLocator the formatter of a dict of them (as many
    // as its locations), else FixedFormatter
    bool setTickLabels(const std::vector<std::string>& labels, std::string* error, bool minor = false);
    std::vector<double> majorTickLocs();  // get_majorticklocs()
    std::vector<double> minorTickLocs(bool all = false);  // get_minorticklocs(); `all`: also those a major tick covers
    // formatter.format_ticks(locs) of the major or the minor formatter (the angles of a polar Axes change the locations too)
    std::vector<std::string> labelsAt(bool major, std::vector<double>* locs);
    std::string offsetString() const;  // formatter.get_offset()
    Tick& firstTick() { return *majorTicks(1)[0]; }
    void minorticksOn();
    void minorticksOff();
    axes::ScalarFormatter* scalarFormatter() const;  // the major formatter, if it is a ScalarFormatter
    // set_ticklabels' **kwargs: `update` applied to both labels of the first `count` major (minor) ticks, made if need
    // be; the ticks made later copy their labels from the first one (_copy_tick_props)
    template <typename Update>
    bool updateTickLabels(bool minor, std::size_t count, Update update) {
        for (Tick* t : minor ? minorTicks(count) : majorTicks(count))
            if (!update(t->label1) || !update(t->label2)) return false;
        return true;
    }
    // set_view_interval(vmin, vmax) without ignore: the view only grows, keeping its direction
    void widenViewInterval(double vmin, double vmax);
    double labelpad;
    std::string labelPosition;  // bottom/top, left/right
    bool autoscaleOn = true;

private:
    void setAutoMinorLocator();
    void updateLabelPosition(Renderer& renderer);
    void updateOffsetTextPosition(const std::vector<transforms::Bbox>& bboxes,
                                  const std::vector<transforms::Bbox>& bboxes2);
    std::vector<Tick*> majorTicks(std::size_t count);
    std::vector<Tick*> minorTicks(std::size_t count);
    friend class Axes3DState;
    bool builtInScalar() const;  // whether the major formatter is the scale's own ScalarFormatter
    Axes& axes_;
    std::shared_ptr<Axis*> self_ = std::make_shared<Axis*>(this);  // what the tickers know this axis by
    bool isX_;
    std::string scale_ = "linear";
    ScaleOptions scaleOptions_;
    bool autoLabelPosition_ = true;  // _autolabelpos
    std::string tickPosition_ = "bottom";  // XAxis._tick_position: where the offset text goes
    TickSwitches majorTickKw_, minorTickKw_;
    std::vector<std::unique_ptr<Tick>> majorTicks_, minorTicks_;

public:
    void setTickEdges(const colors::Spec& color) {  // major_ticks.set_markeredgecolor: of the ticks there are, which the new ones copy
        for (auto& tick : majorTicks_) tick->tick1line.markeredgecolor = tick->tick2line.markeredgecolor = color;
    }

private:
};

// The Axes sharing one direction's view limits (Axes._shared_axes[name].get_siblings), in the order
// matplotlib's Grouper gives them, and the Axis their shared locators and formatters belong to.
struct SharedAxes {
    std::vector<Axes*> members;
    Axis* tickerAxis = nullptr;
};

class Axes : public Artist {
public:
    // a subplot: its cells' position; `kind`: its projection
    Axes(const rc::Params& rc, Figure& figure, const SubplotSpec& spec, AxesKind kind = AxesKind::Rectilinear);
    // Axes(fig, rect): at a position of its own (Figure.add_axes), with no subplot spec when `spec` is unset
    Axes(const rc::Params& rc, Figure& figure, std::shared_ptr<transforms::Bbox> position,
         const std::optional<SubplotSpec>& spec, AxesKind kind = AxesKind::Rectilinear, Axes* host = nullptr,
         transforms::TransformPtr aux = nullptr);
    void draw(Renderer& renderer) override;

    Figure& figure;
    std::optional<SubplotSpec> subplotSpec;  // get_subplotspec
    std::shared_ptr<transforms::Bbox> position;
    std::shared_ptr<transforms::TransformedBbox> bbox;
    std::shared_ptr<transforms::Bbox> viewLim, dataLim;
    std::shared_ptr<transforms::TransformWrapper> transScale;
    transforms::TransformPtr transAxes, transLimits, transData, xaxisTransform, yaxisTransform;
    std::unique_ptr<Patch> patch;      // a Rectangle (a polar Axes': a Wedge)
    std::unique_ptr<Spine> spines[4];  // left, right, bottom, top (polar: polar, start, end, inner)
    AxesKind kind() const { return polar ? AxesKind::Polar : three ? AxesKind::ThreeD : AxesKind::Rectilinear; }
    std::unique_ptr<Axes3DState> three;    // an Axes3D's own state (projection='3d')
    // of an Axes that holds an axis of a 3D one: what the limits given to it add at each end, of their length (those of the data add 1/48)
    bool ofThreeD = false;
    bool clipsGrid = true;  // the grid lines of the ticks stay within the patch
    double limitMargin() const { return ofThreeD && patch->rc().boolean("axes3d.automargin") ? 1.0 / 48 : 0; }  // (as it is when it is asked)
    std::unique_ptr<PolarAxesState> polar;  // a PolarAxes' own state; none for a rectilinear Axes
    // get_xaxis_transform(which) / get_yaxis_transform(which): 'tick1', 'tick2' or 'grid'
    transforms::TransformPtr axisTransform(bool x, const std::string& which);
    // set_clip_path(self.patch) of a child: a Rectangle clips by its box, another patch by its path
    void clipToPatch(Artist& artist) const;
    Spine& spine(const std::string& name);  // spines[name] (the first spine when there is none of that name)
    std::unique_ptr<Axis> xaxis, yaxis;
    std::unique_ptr<Text> title, leftTitle, rightTitle;
    double xmargin, ymargin;
    bool tight = false;  // _tight (None and False alike)
    bool axisOn = true, frameOn = true;

    // get_xaxis_text1_transform(pad) and friends: the transform, then the vertical and horizontal alignment.
    struct TextTransform {
        transforms::TransformPtr transform;
        std::string va, ha;
    };
    TextTransform xaxisTextTransform(int which, double padPoints);
    TextTransform yaxisTextTransform(int which, double padPoints);

    // Axes.add_line: the line in data coordinates, clipped to the Axes, counted in the data limits.
    // Axes.add_line; the line keeps its transform when it was set (axhline, axvline)
    Line2D& addLine(std::unique_ptr<Line2D> line, bool keepTransform = false);
    Patch& addPatch(std::unique_ptr<Patch> patch);  // Axes.add_patch
    // Axes.add_artist of a patch: in data coordinates, clipped to the Axes, but no data limits
    // Axes.add_artist of another artist (a quiver key): its transform transData unless set, no data limits
    Artist* legendAsChild = nullptr;  // the legend, once add_artist made it a child (another legend() call keeps it)
    Artist& addOtherArtist(std::unique_ptr<Artist> artist);
    Text& addText(std::unique_ptr<Text> text);          // Axes._add_text, as Axes.text does it
    // Axes.add_image: a child in data coordinates (no data limits: AxesImage.set_extent does those)
    Artist& addImage(std::unique_ptr<Artist> image);
    // Axes.contains_point(point): the pixel point in the patch's path, grown by a contour of 1 pixel
    bool containsPoint(double x, double y) const;
    // What a new line takes from the property cycle (_get_lines' _PropCycle.getdefaults): the properties
    // of the next entry that are not among those given. With all of them given the cycle stays.
    std::vector<std::pair<std::string, support::Json>> lineDefaults(const std::vector<std::string>& given);
    // What a new polygon of fill takes from the patches' cycle (_get_patches_for_fill's
    // _PropCycle.getdefaults(kw, ignore)): the next entry less the `ignore`d properties, when `given`
    // leaves one of those unset; else nothing, and the cycle stays.
    std::vector<std::pair<std::string, support::Json>> patchDefaults(const std::vector<std::string>& given,
                                                                     const std::vector<std::string>& ignore);
    // set_prop_cycle: the Axes' own cycle ({"$cycler": ...}), or unset for rcParams["axes.prop_cycle"]; both the
    // lines' and the patches' start again
    void setPropCycle(const std::optional<support::Json>& cycler);
    // The patches' own cycle (_get_patches_for_fill.get_next_color), used by scatter and fills.
    colors::Spec nextPatchColor() { return nextColor(propCycle_, &patchCycleIndex_); }
    // The lines' cycle (_get_lines.get_next_color), used by hist.
    colors::Spec nextLineColor() { return nextColor(lineCycle_->entries, &lineCycle_->index); }
    // Axes.add_collection(autolim=True): a pending autoscale runs first, then the data limits grow
    // by the collection's and an autoscale is requested.
    Collection& addCollection(std::unique_ptr<Collection> collection, bool autolim = true, bool autoscale = true);
    // vlines / hlines: add_collection(autolim=False), then the corners of the collection's data box
    // (nanmin / nanmax) grow the data limits and an autoscale is requested.
    Collection& addLinesCollection(std::unique_ptr<Collection> collection);
    void requestAutoscaleView(bool x, bool y);
    // autoscale_view(tight=, scalex=True, scaley=True) at once (`tight` unset keeps _tight)
    void autoscaleViewNow(std::optional<bool> tightValue, bool scalex = true, bool scaley = true) {
        if (tightValue) tight = *tightValue;
        autoscaleView(scalex, scaley);
    }
    // update_datalim(xys): nothing unless some value is finite; then the data limits grow by the points
    // relim(visible_only): the data limits again from the lines, patches, images and collections that count for them
    void relim(bool visibleOnly);
    void updateDatalim(const std::vector<std::array<double, 2>>& xys, bool updatex = true, bool updatey = true);
    void setScale(bool x, const std::string& name, const AxisScaleOptions& options = AxisScaleOptions());  // set_xscale / set_yscale
    void unstaleViewLim();                            // what reading Axes.viewLim does first
    // _unit_change_handler, of every Axes sharing the axis that has got its first units: relim and an autoscale to come
    void unitsChanged(bool onX);
    void clearStale(bool x) { (x ? staleX_ : staleY_) = false; }
    // Axes.sharex / sharey: this Axes joins `other`'s group, uses its tickers and takes its limits.
    void share(bool x, Axes& other);
    // sharex(other) / sharey(other) of an Axes already made: share, then other's limits (emit=False), autoscaling
    // and scale. The transform to pixels keeps the scale it had, as matplotlib's does, until a scale is set.
    void shareAfter(bool x, Axes& other);
    // The Axes whose x (y) axis this one shares (_sharex, _sharey): the one it was made with or joined to, itself
    // after sharex(itself); none before
    Axes* sharedWith[2] = {nullptr, nullptr};
    // clear(): the artists, titles, labels, limits, scales, ticks, margins and cycle of a new Axes; its place, aspect,
    // colours, tick parameters and shared axes stay (not for a polar Axes)
    void clear();
    // Figure._remove_axes: out of the Axes it shares an axis with, or is a twin of; the first of those left takes the tickers
    void leaveGroups();
    // twinx() (`x`: the twin shares x) / twiny(): an Axes in the same cells sharing that axis, its other one on
    // the right (top), with no patch of its own; false and why when this Axes has no subplot spec
    Axes* twin(bool x, std::string* error);
    // _update_twinned_axes_patch_visibility: of the twinned Axes only the lowest (zorder, then the order
    // made) draws its patch, if its frame is on
    void updateTwinnedPatchVisibility();
    std::shared_ptr<std::vector<Axes*>> twinned;  // _twinned_axes' group (none: not twinned)
    const SharedAxes& shared(bool x) const { return *shared_[x ? 0 : 1]; }
    // _label_outer_xaxis / _label_outer_yaxis: the tick labels and offset texts of the inner sides go.
    void labelOuter(bool x, bool removeInnerTicks = false);
    std::array<double, 2> minpos{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity()};
    std::vector<std::unique_ptr<Artist>> children;  // _children: lines, ...
    std::unique_ptr<Artist> legend;                  // legend_
    // The errorbar calls' containers, which a legend lists under their labels
    std::vector<ErrorbarContainer> containers;
    // artists a container refers to that the Axes does not draw (a polar errorbar's cap lines)
    std::vector<std::unique_ptr<Artist>> detached;

    // get_tightbbox(renderer, for_layout_only=): the box of the Axes with its decorations; nullopt
    // when the Axes is invisible.
    std::optional<transforms::Bbox> tightbbox(Renderer& renderer, bool forLayoutOnly);
    void setPosition(const transforms::BboxBase& pos);  // _set_position(pos, which='both'), of its twins too
    void setActivePosition(const std::array<double, 4>& points);  // the same with which='active'
    // set_aspect: a number (height of one data unit over its width), or unset for 'auto'; adjustable
    // 'box' (the Axes' box shrinks); anchor: where the shrunk box sits in the original (Bbox.coefs)
    std::optional<double> aspect;
    // set_adjustable: 'box' (the box shrinks to the aspect) or 'datalim' (the data limits grow to it; twins and
    // Axes with a box aspect)
    std::string adjustable = "box";
    std::array<double, 2> anchor{0.5, 0.5};
    // apply_aspect(): the active position from the original one and the aspect
    void applyAspect();
    std::pair<double, double> widenedLimits(const Axis& axis, double lower, double upper, double margin) const;
    void autoscaleHeld();  // Axes3D._autoscale_axis
    // set_box_aspect: the height of the Axes' box over its width (adjustable then 'datalim'); unset: none
    std::optional<double> boxAspect;
    // a colorbar's _ColorbarAxesLocator: the position apply_aspect starts from, from the original one (it may
    // change boxAspect too)
    std::function<std::array<double, 4>(const std::array<double, 4>&)> colorbarLocator;
    // set_subplotspec: the Axes moved to these cells (its position follows)
    void setSubplotspec(const SubplotSpec& spec);
    bool hasColorbar = false;  // a colorbar is drawn in this Axes (_colorbar)
    // the colorbars made beside this Axes (_colorbars), and of a colorbar's Axes what made it (_colorbar_info)
    std::vector<Axes*> colorbars;
    struct ColorbarInfo {
        std::vector<Axes*> parents;
        std::string location;
        double shrink = 1, fraction = 0.15, aspect = 20, pad = 0.05;
        std::array<double, 2> anchor{0.5, 0.5}, panchor{0.5, 0.5};
    };
    std::optional<ColorbarInfo> colorbarInfo;
    // spines added to the four (a colorbar's outline), drawn after them
    std::vector<std::unique_ptr<Artist>> extraSpines;
    const Patch* outline = nullptr;  // spines["outline"]: the colorbar's, one of extraSpines, its extensions included
    std::array<double, 4> outlineExtent() const;  // spines.get("outline", self).get_window_extent()
    std::optional<double> rasterizationZorder;  // set_rasterization_zorder: the artists up to it are drawn as one image
    bool aspectFrozen = false;  // (adjust_bbox makes apply_aspect a no-op while a tight save draws)
    std::shared_ptr<transforms::Bbox> originalPosition;  // get_position(original=True)
    // _TransformedBoundsLocator(bounds, transform): the position at draw time, the bounds through the transform
    // and back from transSubfigure (an inset)
    struct Locator {
        std::array<double, 4> bounds;  // x0, y0, width, height
        transforms::TransformPtr transform;
    };
    std::optional<Locator> locator;
    std::array<double, 4> locatorPosition() const;  // locator(self, renderer).get_points()
    // The cell of a divider (axes_grid1) that the Axes is in: its corners; and the cells of a grid that it takes for the tight layout, if any
    std::function<std::array<double, 4>()> dividerCell;
    std::function<std::optional<SubplotSpec>()> dividerSpec;
    // inset_axes(bounds, zorder=5): a child Axes (drawn with this one's artists) at bounds in this Axes'
    // coordinates
    // (or what `within` gives)
    Axes* insetAxes(const std::array<double, 4>& bounds, double z, const transforms::TransformPtr& within = nullptr);
    // the points through what is left of `t` before transData, when any part of it is in data coordinates
    void toDataCoordinates(const transforms::TransformPtr& t, std::vector<std::array<double, 2>>* points) const;
    std::vector<std::unique_ptr<Axes>> childAxes;
    // axes_grid1.parasite_axes: a HostAxes draws what its parasites have among its own artists; a ParasiteAxes is where its
    // host is, takes its colours from the host's cycle, and has nothing visible at first
    bool isHost = false;
    bool placedAlone = false;  // of a parasite, while its tight box is asked
    std::vector<std::unique_ptr<Axes>> parasites, removedParasites;
    Axes* host = nullptr;                 // _parent_axes
    transforms::TransformPtr transAux;    // before the host's transData, in place of limits of its own
    enum class ViewlimMode { None, Equal, Transform };
    ViewlimMode viewlimMode = ViewlimMode::None;
    Axes* addParasite(const transforms::TransformPtr& aux, ViewlimMode mode);
    enum class TwinKind { X, Y, Both };
    Axes* parasiteTwin(TwinKind kind, const transforms::TransformPtr& aux);  // HostAxes.twinx / twiny / twin
    void removeParasite(Axes& parasite);
    void limitsChanged();                 // the host's xlim_changed and ylim_changed: ParasiteAxesBase._sync_lims
    std::vector<std::shared_ptr<AxisLines>> clearedLines;
    std::shared_ptr<AxisLines> axisLines;  // of an axisartist.Axes: the axes it draws in place of its own
    void toggleSide(const std::string& side, std::optional<bool> ticks, std::optional<bool> ticklabels, std::optional<bool> name);  // its toggle
    void showSide(const std::string& side, bool on);  // mpl_axes.SimpleAxisArtist.set_visible
    // secondary_xaxis / secondary_yaxis(location, functions): a child SecondaryAxis whose limits are the
    // parent's through the forward function, at `location` ('top' / 'bottom' or 'right' / 'left', or a
    // fraction of the parent's height or width); the functions are (forward, inverse)
    Axes* secondaryAxis(bool x, const std::string& location, double pos, std::shared_ptr<const support::PyLambda> forward,
                        std::shared_ptr<const support::PyLambda> inverse, const transforms::TransformPtr& within = nullptr);
    struct Secondary {
        Axes* parent = nullptr;
        bool x = true;  // _orientation
        std::shared_ptr<const support::PyLambda> forward, inverse;  // _functions
        std::optional<std::string> parentScale;  // _parentscale
        bool ticksSet = false;                   // _ticks_set
        std::array<std::string, 2> locstrings;  // _locstrings
    };
    std::optional<Secondary> secondary;
    void setSecondaryLims();   // SecondaryAxis._set_lims
    void setSecondaryScale();  // SecondaryAxis._set_scale
    // SecondaryAxis.set_alignment(align): which side the spine, ticks and label are on
    bool setAlignment(const std::string& align, std::string* error);
    void setSecondaryColor(const colors::Spec& color);  // SecondaryAxis.set_color (with tick_params' colors)

    // Axes.set_title(label, loc=, pad=, y=)
    Text& setTitle(const std::string& label, const std::string& loc, std::optional<double> pad, std::optional<double> y);

private:
    void setLimAndTransforms();
    void makeTitles();  // the three empty titles
    void setTitleOffsetTrans(double points);
    void updateTitlePosition(Renderer& renderer);
    friend class Axes3DState;
    void autoscaleView(bool scalex, bool scaley);
    void updateTransScale();
    bool autotitlepos_ = true;
    bool ignoreExistingDataLimits_ = true;
    bool staleX_ = false, staleY_ = false;
    std::shared_ptr<SharedAxes> shared_[2];  // x, y
    rc::CycleEntries propCycle_;  // the cycle in use
    std::size_t patchCycleIndex_ = 0;
    struct LineCycle {  // _get_lines, which a parasite has of its host
        rc::CycleEntries entries;
        std::size_t index = 0;
    };
    std::shared_ptr<LineCycle> lineCycle_ = std::make_shared<LineCycle>(LineCycle{propCycle_, 0});
    static colors::Spec nextColor(const rc::CycleEntries& cycle, std::size_t* index);
    void updateFromPath(const std::vector<double>& xy, bool updatex, bool updatey);
    void updateLimits(Line2D& line);  // _update_line_limits, _update_patch_limits, _update_collection_limits
    void updateLimits(const Patch& p);
    void updateLimits(Collection& c);
};

// cbook._g_sig_digits(value, delta): the significant digits to %g-format value known to within delta; nothing where
// matplotlib raises
std::optional<int> gSigDigits(double value, double delta);

}  // namespace calculate_plot::engine
