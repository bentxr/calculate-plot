// Derived from Matplotlib 3.11.2: lib/mpl_toolkits/axisartist/axis_artist.py, axislines.py and axisline_style.py.
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/axis_artist.hpp"

#include "engine/figure.hpp"
#include "engine/grid_helper.hpp"
#include "engine/renderer.hpp"
#include "support/raised.hpp"
#include "engine/text_path.hpp"
#include "text/font_manager.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::engine {

using transforms::Affine2D;
using transforms::Bbox;
using transforms::TransformPtr;

namespace {

constexpr double kPi = 3.141592653589793;

bool closeToUnit(double v) {  // _interval_contains_close((0, 1), v)
    const double tol = 1e-10;
    return 0 - tol <= v && v <= 1 + tol;
}

std::array<double, 2> toXY(int nth, double value, double other) { return nth == 0 ? std::array<double, 2>{value, other} : std::array<double, 2>{other, value}; }

// The labels and locations of an axis' tickers
void tickers(Axis& axis, bool major, std::vector<double>* locs, std::vector<std::string>* labels) {
    *locs = major ? axis.majorTickLocs() : axis.minorTickLocs(true);
    *labels = axis.labelsAt(major, locs);
}

class FixedHelper : public AxisHelper {
public:
    explicit FixedHelper(const std::string& side) : AxisHelper(side == "bottom" || side == "top" ? 0 : 1), pos_(side == "top" || side == "right" ? 1 : 0) {}
    Path line(Axes& axes) const override {
        const auto a = toXY(nth_, 0, pos_), b = toXY(nth_, 1, pos_);
        return Path::make({a[0], a[1], b[0], b[1]}, {}, axes.rc());
    }
    TransformPtr lineTransform(Axes& axes) const override { return axes.transAxes; }
    TransformPtr labelTransform(Axes& axes) const override { return axes.transAxes; }
    std::optional<LabelAt> label(Axes&) const override { return LabelAt{toXY(nth_, 0.5, pos_), nth_ == 0 ? 0.0 : 90.0}; }
    TransformPtr tickTransform(Axes& axes) const override { return nth_ == 0 ? axes.xaxisTransform : axes.yaxisTransform; }
    void ticks(Axes& axes, std::vector<TickAt>* major, std::vector<TickAt>* minor) const override {
        Axis& axis = nth_ == 0 ? *axes.xaxis : *axes.yaxis;
        for (auto* out : {major, minor}) {
            std::vector<double> locs;
            std::vector<std::string> labels;
            tickers(axis, out == major, &locs, &labels);
            const TransformPtr toAxes = transforms::compose(tickTransform(axes), axes.transAxes->inverted());
            for (std::size_t i = 0; i < locs.size(); ++i) {
                const auto c = toXY(nth_, locs[i], pos_);
                if (closeToUnit(toAxes->transform(c[0], c[1])[std::size_t(nth_)])) out->push_back({c, nth_ == 0 ? 90.0 : 0.0, nth_ == 0 ? 0.0 : 90.0, labels[i]});
            }
        }
    }

private:
    double pos_;
};

class FloatingHelper : public AxisHelper {
public:
    FloatingHelper(int nth, double value) : AxisHelper(nth), value_(value) {}
    Path line(Axes& axes) const override {
        const double across = place(axes);
        const auto a = toXY(nth_, 0, across), b = toXY(nth_, 1, across);
        return Path::make({a[0], a[1], b[0], b[1]}, {}, axes.rc());
    }
    TransformPtr lineTransform(Axes& axes) const override { return axes.transAxes; }
    TransformPtr labelTransform(Axes& axes) const override { return axes.transAxes; }
    std::optional<LabelAt> label(Axes& axes) const override {
        const double across = place(axes);
        if (!(0 <= across && across <= 1)) return std::nullopt;
        return LabelAt{toXY(nth_, 0.5, across), nth_ == 0 ? 0.0 : 90.0};
    }
    TransformPtr tickTransform(Axes& axes) const override { return axes.transData; }
    void ticks(Axes& axes, std::vector<TickAt>* major, std::vector<TickAt>* minor) const override {
        Axis& axis = nth_ == 0 ? *axes.xaxis : *axes.yaxis;
        for (auto* out : {major, minor}) {
            std::vector<double> locs;
            std::vector<std::string> labels;
            tickers(axis, out == major, &locs, &labels);
            const TransformPtr toAxes = dataToAxes(axes);
            for (std::size_t i = 0; i < locs.size(); ++i) {
                const auto c = toXY(nth_, locs[i], value_), in = toAxes->transform(c[0], c[1]);
                if (0 <= in[0] && in[0] <= 1 && 0 <= in[1] && in[1] <= 1) out->push_back({c, nth_ == 0 ? 90.0 : 0.0, nth_ == 0 ? 0.0 : 90.0, labels[i]});
            }
        }
    }

private:
    static TransformPtr dataToAxes(Axes& axes) {  // transData - transAxes
        if (axes.transAux) return transforms::compose(axes.transData, axes.transAxes->inverted());
        return transforms::compose(axes.transScale, axes.transLimits);
    }
    double place(Axes& axes) const { return dataToAxes(axes)->transform(value_, value_)[std::size_t(1 - nth_)]; }
    double value_;
};

const char* opposite(const std::string& side) { return side == "left" ? "right" : side == "right" ? "left" : side == "top" ? "bottom" : "top"; }

bool blank(const std::string& s) { return s.find_first_not_of(" \t\n\r\f\v") == std::string::npos; }

}  // namespace

std::shared_ptr<AxisHelper> fixedAxisHelper(const std::string& side) { return std::make_shared<FixedHelper>(side); }
std::shared_ptr<AxisHelper> floatingAxisHelper(int nth, double value) { return std::make_shared<FloatingHelper>(nth, value); }

AxisTicks::AxisTicks(const rc::Params& rc, Axis& axis, double size, std::string tickDirection)
    : Line2D(rc, {0.0}, {0.0}), ticksize(size), direction(std::move(tickDirection)), axis_(axis) {
    snap = true;
}

void AxisTicks::draw(Renderer& renderer) {
    if (!visible) return;
    const Line2D& reference = axis_.firstTick().tick1line;
    GC gc = renderer.newGc();
    const auto edge = *colors::toRgba(autoEdge ? autoColor ? reference.markeredgecolor : color : markeredgecolor, std::nullopt, rc_, nullptr);
    gc.setForeground(std::vector<double>(edge.begin(), edge.end()));
    gc.linewidth = autoWidth ? reference.markeredgewidth : markeredgewidth;
    gc.setAlpha(alpha);
    const Path mark = Path::make(direction == "in" ? std::vector<double>{0, 0, 1, 0} : direction == "out" ? std::vector<double>{-1, 0, 0, 0} : std::vector<double>{-0.5, 0, 0.5, 0}, {}, rc_);
    const double size = renderer.pointsToPixels(ticksize);
    for (const auto& [at, angle] : places) {
        const Path where = transformPathNonAffine(Path::make({at[0], at[1]}, {}, rc_), *transform);
        Affine2D placed;
        placed.scale(size);
        Affine2D turned;
        turned.rotateDeg(angle);
        renderer.drawMarkers(gc, mark, transforms::dot(turned.matrix(), placed.matrix()), where, transform->matrix(), std::nullopt);
    }
}

AxisLabelText::AxisLabelText(const rc::Params& rc, Axis& axis, std::string s) : Text(rc, 0, 0, std::move(s)), axis_(axis) { rotationMode = "anchor"; }

colors::Rgba AxisLabelText::axisColor() const { return axis_.label.color; }

template <class F>
void AxisLabelText::placed(F f) {
    const TransformPtr before = transform;
    const double angle = rotation(), theta = refAngle * (kPi / 180);
    const colors::Rgba own = color;
    const std::string words = text;
    if (words == "__from_axes__") text = axis_.label.text;
    if (autoColor) color = axisColor();
    auto away = std::make_shared<Affine2D>();
    away->translate(offsetRadius_ * std::cos(theta), offsetRadius_ * std::sin(theta));
    transform = transforms::compose(before, away);
    setRotation((refAngle + 90) + angle);
    f();
    transform = before;
    setRotation(angle);
    color = own, text = words;
}

void AxisLabelText::drawPlaced(Renderer& renderer) {
    if (visible) placed([&] { Text::draw(renderer); });
}

Bbox AxisLabelText::extentPlaced(Renderer& renderer) {
    Bbox box({0, 0, 0, 0});
    placed([&] { box = Text::windowExtent(renderer); });
    return box;
}

void AxisLabelText::draw(Renderer& renderer) {
    if (!visible) return;
    offsetRadius_ = externalPad + renderer.pointsToPixels(pad);
    drawPlaced(renderer);
}

Bbox AxisLabelText::windowExtent(Renderer& renderer) {
    if (!visible) return Bbox({0, 0, 0, 0});  // (None)
    offsetRadius_ = externalPad + renderer.pointsToPixels(pad);
    return extentPlaced(renderer);
}

void AxisLabelText::setAxisDirection(const std::string& side) {
    setDefaultAlignment(side);
    setDefaultAngle(side);
}
void AxisLabelText::setDefaultAlignment(const std::string& side) {
    verticalAlignment = side == "left" || side == "top" ? "bottom" : "top";
    horizontalAlignment = "center";
}
void AxisLabelText::setDefaultAngle(const std::string& side) { setRotation(side == "left" || side == "top" ? 180.0 : 0.0); }

AxisTickLabels::AxisTickLabels(const rc::Params& rc, Axis& axis) : AxisLabelText(rc, axis, "") {}

colors::Rgba AxisTickLabels::axisColor() const { return axis_.firstTick().label1.color; }

void AxisTickLabels::setAxisDirection(const std::string& side) {
    AxisLabelText::setAxisDirection(side);
    side_ = side;
}
void AxisTickLabels::setDefaultAlignment(const std::string& side) {
    const bool across = side == "left" || side == "right";
    verticalAlignment = across ? "center" : "baseline";
    horizontalAlignment = side == "left" ? "right" : side == "right" ? "left" : "center";
}
void AxisTickLabels::setDefaultAngle(const std::string& side) { setRotation(side == "left" ? 90.0 : side == "right" ? -90.0 : side == "top" ? 180.0 : 0.0); }
void AxisTickLabels::invertAxisDirection() { setAxisDirection(opposite(side_)); }

std::array<double, 2> AxisTickLabels::offsets(Renderer& renderer) const {
    std::vector<TextMetrics> sizes;
    const FontSpec spec{text::findFontsByProps(font, rc_), font.size, font};
    for (const Place& p : places) {
        if (blank(p.label)) continue;
        std::string clean = p.label;
        const bool math = parseMath && isMathText(clean);
        for (std::size_t i = 0; parseMath && !math && (i = clean.find("\\$", i)) != std::string::npos; ++i) clean.erase(i, 1);
        sizes.push_back(renderer.textWidthHeightDescent(clean, spec, math));
    }
    if (sizes.empty()) return {0, 0};
    const auto largest = [&](auto of) {
        double most = of(sizes[0]);
        for (const TextMetrics& m : sizes) most = std::max(most, of(m));
        return most;
    };
    double r = 0, pad_ = 0;
    if (side_ == "left" || side_ == "right") {
        pad_ = largest([](const TextMetrics& m) { return m.width; });
        if (horizontalAlignment == (side_ == "left" ? "left" : "right")) r = pad_;
        else if (horizontalAlignment == "center") r = .5 * pad_;
    } else {
        pad_ = largest([](const TextMetrics& m) { return m.height; });
        if (verticalAlignment == (side_ == "bottom" ? "bottom" : "top")) r = pad_;
        else if (verticalAlignment == "center") r = .5 * pad_;
        else if (verticalAlignment == "baseline") {
            const double ascent = largest([](const TextMetrics& m) { return m.height - m.descent; }), descent = largest([](const TextMetrics& m) { return m.descent; });
            r = side_ == "bottom" ? ascent : descent;
            pad_ = ascent + descent;
        }
    }
    return {r, pad_};
}

void AxisTickLabels::draw(Renderer& renderer) {
    if (!visible) {
        axislabelPad = externalPad;
        return;
    }
    const auto [r, total] = offsets(renderer);
    const double away = externalPad + renderer.pointsToPixels(pad);
    offsetRadius_ = r + away;
    for (const Place& p : places) {
        if (blank(p.label)) continue;
        refAngle = p.angle, x = p.at[0], y = p.at[1], text = p.label;
        drawPlaced(renderer);
    }
    axislabelPad = total + away;
}

std::vector<Bbox> AxisTickLabels::windowExtents(Renderer& renderer) {
    if (!visible) {
        axislabelPad = externalPad;
        return {};
    }
    const auto [r, total] = offsets(renderer);
    const double away = externalPad + renderer.pointsToPixels(pad);
    offsetRadius_ = r + away;
    std::vector<Bbox> all;
    for (const Place& p : places) {
        refAngle = p.angle, x = p.at[0], y = p.at[1], text = p.label;
        all.push_back(extentPlaced(renderer));
    }
    axislabelPad = total + away;
    return all;
}

AxisLineArrow::AxisLineArrow(const rc::Params& rc, TransformPtr lineTransform, double size)
    : FancyArrowPatch(rc, {0, 0}, {0, 0}), lineTransform_(std::move(lineTransform)), line_(Path::make({0, 0, 0, 1}, {}, rc)), size_(size) {
    shrinkA = shrinkB = 0;
    mutationScale = size;
    transform = std::make_shared<transforms::IdentityTransform>(), transformSet = true;
    original = line_;
}

void AxisLineArrow::extend() {
    std::vector<double> v = *line_.vertices;
    for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
        const auto p = lineTransform_->transform(v[i], v[i + 1]);
        v[i] = p[0], v[i + 1] = p[1];
    }
    const std::size_t n = v.size();
    if (n < 4) return;
    const double x1 = v[n - 2], y1 = v[n - 1], theta = std::atan2(y1 - v[n - 3], x1 - v[n - 4]);
    v.push_back(x1 + std::cos(theta) * mutationScale), v.push_back(y1 + std::sin(theta) * mutationScale);
    std::vector<unsigned char> codes = line_.codes ? *line_.codes : std::vector<unsigned char>{};
    if (!codes.empty()) codes.push_back(2);
    original = Path::make(std::move(v), std::move(codes), rc_);
}

void AxisLineArrow::draw(Renderer& renderer) {
    extend();
    FancyArrowPatch::draw(renderer);
}

AxisArtist::AxisArtist(const rc::Params& rc, Axes& axes, std::shared_ptr<AxisHelper> helper, std::optional<std::array<double, 2>> offset, const std::string& side)
    : Artist(rc), axes_(axes), axis_(side == "left" || side == "right" ? *axes.yaxis : *axes.xaxis), helper_(std::move(helper)) {
    zorder = 2.5;
    const auto away = offset.value_or(std::array<double, 2>{0, 0});
    auto inches = std::make_shared<Affine2D>();
    inches->scale(1.0 / 72);
    offsetTransform_ = std::make_shared<transforms::ScaledTranslation>(away[0], away[1], transforms::compose(inches, axes.figure.dpiScaleTrans));
    initLine();
    const std::string name = axis_.isX() ? "xtick" : "ytick";
    const TransformPtr at = transforms::compose(helper_->tickTransform(axes), offsetTransform_);
    const double labelSize = text::fontSizeOf(rc.value(name + ".labelsize"), rc);
    for (const bool major : {true, false}) {
        const std::string which = name + (major ? ".major" : ".minor");
        auto ticks = std::make_unique<AxisTicks>(rc, axis_, rc.number(which + ".size"), rc.text(name + ".direction"));
        ticks->transform = at, ticks->transformSet = true;
        (major ? majorTicks : minorTicks) = std::move(ticks);
        auto labels = std::make_unique<AxisTickLabels>(rc, axis_);
        labels->transform = at, labels->transformSet = true, labels->figure = &axes.figure;
        labels->font.size = labelSize, labels->pad = rc.number(which + ".pad");
        (major ? majorTicklabels : minorTicklabels) = std::move(labels);
    }
    // _init_offsetText
    const AnnotationCoords fraction = AnnotationCoords::named("axes fraction"), points = AnnotationCoords::named("offset points");
    const bool left = side == "left", right = side == "right", bottom = side == "bottom";
    offsetText = std::make_unique<Annotation>(rc, axes, "", std::array<double, 2>{left ? 0.0 : 1.0, bottom ? 0.0 : 1.0}, std::array<double, 2>{0, 0}, fraction, points, std::nullopt);
    offsetText->setColor(rc.text("xtick.color"));
    offsetText->horizontalAlignment = right ? "left" : "right";
    offsetText->verticalAlignment = bottom ? "top" : "bottom";
    offsetText->figure = &axes.figure;
    // _init_label
    axisLabel = std::make_unique<AxisLabelText>(rc, axis_, "__from_axes__");
    axisLabel->autoColor = true;
    axisLabel->font.size = text::fontSizeOf(rc.value("axes.labelsize"), rc);
    axisLabel->font.weight = axis_.label.font.weight;  // (axes.labelweight, which the axis' own label has at first)
    axisLabel->transform = transforms::compose(helper_->labelTransform(axes), offsetTransform_), axisLabel->transformSet = true;
    axisLabel->figure = &axes.figure;
    setAxisDirection(side);
}

void AxisArtist::setAxisDirection(const std::string& side) {
    majorTicklabels->setAxisDirection(side);
    axisLabel->setAxisDirection(side);
    const bool plus = side != "left" && side != "top";
    setTicklabelDirection(plus);
    setAxislabelDirection(plus);
}

void AxisArtist::invertTicklabelDirection() {
    ticklabelAngle_ = ticklabelAngle_ == 0 ? 180 : 0;
    majorTicklabels->invertAxisDirection();
    minorTicklabels->invertAxisDirection();
}

void AxisArtist::setAxislineStyle(const LineStyle& style) {
    style_ = style;
    initLine();
}

void AxisArtist::initLine() {
    const TransformPtr at = transforms::compose(helper_->lineTransform(axes_), offsetTransform_);
    if (style_) {
        auto arrow = std::make_unique<AxisLineArrow>(rc_, at, style_->size);
        std::string error;
        if (!ArrowStyle::make(style_->filled ? "-|>" : "->", {}, &arrow->arrowStyle, &error)) return support::noteRaised(error);
        if (style_->filled) arrow->setFacecolor(style_->facecolor ? *style_->facecolor : colors::Spec(rc_.text("axes.edgecolor")));
        line_ = std::move(arrow);
        return;
    }
    auto line = std::make_unique<PathPatch>(rc_, helper_->line(axes_));
    line->setEdgecolor(colors::Spec(rc_.text("axes.edgecolor")));
    line->setFacecolor(colors::Spec(rc_.text("axes.edgecolor")));
    line->setFill(false);
    line->setLinewidth(rc_.number("axes.linewidth"));
    line->capstyle = rc_.text("lines.solid_capstyle"), line->joinstyle = rc_.text("lines.solid_joinstyle");
    line->transform = at, line->transformSet = true;
    line_ = std::move(line);
}

void AxisArtist::updateLine() {
    if (auto* arrow = dynamic_cast<AxisLineArrow*>(line_.get())) {
        arrow->setPath(helper_->line(axes_));
        arrow->setLineMutationScale(majorTicklabels->font.size);
        return;
    }
    static_cast<PathPatch&>(*line_).setPath(helper_->line(axes_));
}

void AxisArtist::updateTicks(Renderer& renderer) {
    const std::string& direction = majorTicks->direction;
    majorTicklabels->externalPad = minorTicklabels->externalPad =
        renderer.pointsToPixels(majorTicks->ticksize) * (direction == "in" ? 0 : direction == "inout" ? 0.5 : 1) * (majorTicks->visible ? 1 : 0);
    std::vector<AxisHelper::TickAt> major, minor;
    helper_->ticks(axes_, &major, &minor);
    const auto take = [&](const std::vector<AxisHelper::TickAt>& from, AxisTicks& ticks, AxisTickLabels& labels) {
        ticks.places.clear(), labels.places.clear();
        for (const auto& t : from) {
            const double angle = t.tangent - 90 + ticklabelAngle_;
            double between = std::fmod(angle - t.normal, 360);
            if (between < 0) between += 360;
            ticks.places.push_back({t.at, 90 <= between && between <= 270 ? t.normal : t.normal + 180});
            labels.places.push_back({t.at, angle, t.label});
        }
    };
    take(major, *majorTicks, *majorTicklabels);
    take(minor, *minorTicks, *minorTicklabels);
}

void AxisArtist::updateLabel(Renderer&) {
    if (!axisLabel->visible) return;
    const auto inside = [](const AxisTicks& t) { return t.ticksize * (t.direction == "in" ? 1 : t.direction == "inout" ? 0.5 : 0) * (t.visible ? 1 : 0); };
    axisLabel->externalPad = ticklabelAngle_ != axislabelAngle_ ? std::max(inside(*majorTicks), inside(*minorTicks)) : std::max(majorTicklabels->axislabelPad, minorTicklabels->axislabelPad);
    const auto at = helper_->label(axes_);
    if (!at) return;
    axisLabel->refAngle = (at->tangent - 90) + axislabelAngle_;
    axisLabel->x = at->at[0], axisLabel->y = at->at[1];
}

void AxisArtist::draw(Renderer& renderer) {
    if (!visible) return;
    static const char* const group = "mpl_toolkits.axisartist.axis_artist";
    renderer.openGroup(group, gid);
    helper_->updateLim(axes_);
    updateTicks(renderer);
    majorTicks->draw(renderer);
    majorTicklabels->draw(renderer);
    minorTicks->draw(renderer);
    minorTicklabels->draw(renderer);
    if (majorTicklabels->visible || minorTicklabels->visible) {
        offsetText->text = axis_.offsetString();
        offsetText->font.size = majorTicklabels->font.size;
        offsetText->x = 0, offsetText->y = majorTicklabels->pad + majorTicklabels->font.size + 2;
        offsetText->draw(renderer);
    }
    updateLine();
    line_->draw(renderer);
    updateLabel(renderer);
    axisLabel->draw(renderer);
    renderer.closeGroup(group);
}

std::optional<Bbox> AxisArtist::tightbbox(Renderer& renderer) {
    if (!visible) return std::nullopt;
    helper_->updateLim(axes_);
    updateTicks(renderer);
    updateLabel(renderer);
    updateLine();
    std::vector<Bbox> all = majorTicklabels->windowExtents(renderer);
    for (const Bbox& b : minorTicklabels->windowExtents(renderer)) all.push_back(b);
    all.push_back(axisLabel->windowExtent(renderer));
    all.push_back(offsetText->windowExtent(renderer));
    if (auto* arrow = dynamic_cast<AxisLineArrow*>(line_.get())) arrow->extend();
    auto b = line_->windowExtent().points();
    if (line_->clipOn && line_->clipBox) {  // Artist.get_tightbbox: cut by the clip box
        const auto c = line_->clipBox->points();
        b = {std::max(b[0], std::min(c[0], c[2])), std::max(b[1], std::min(c[1], c[3])), std::min(b[2], std::max(c[0], c[2])), std::min(b[3], std::max(c[1], c[3]))};
        if (b[0] > b[2] || b[1] > b[3]) b = {0, 0, 0, 0};
    }
    all.push_back(Bbox(b));
    std::optional<std::array<double, 4>> out;
    for (const Bbox& one : all) {
        if (one.width() == 0 && one.height() == 0) continue;
        const auto p = one.points();
        const std::array<double, 4> o{std::min(p[0], p[2]), std::min(p[1], p[3]), std::max(p[0], p[2]), std::max(p[1], p[3])};
        if (!out) out = o;
        else out = std::array<double, 4>{std::min((*out)[0], o[0]), std::min((*out)[1], o[1]), std::max((*out)[2], o[2]), std::max((*out)[3], o[3])};
    }
    return out ? std::optional<Bbox>(Bbox(*out)) : std::nullopt;
}

void AxisArtist::toggle(std::optional<bool> all, std::optional<bool> ticks, std::optional<bool> ticklabels, std::optional<bool> label_) {
    if (!ticks) ticks = all;
    if (!ticklabels) ticklabels = all;
    if (!label_) label_ = all;
    if (ticks) majorTicks->visible = minorTicks->visible = *ticks;
    if (ticklabels) majorTicklabels->visible = minorTicklabels->visible = *ticklabels;
    if (label_) axisLabel->visible = *label_;
}

AxisArtist* AxisLines::find(const std::string& name) const {
    for (const auto& [key, artist] : named)
        if (key == name) return artist;
    return nullptr;
}

void AxisLines::put(const std::string& name, AxisArtist* artist) {
    for (auto& [key, held] : named)
        if (key == name) return void(held = artist);
    named.emplace_back(name, artist);
}

void AxisLines::updateGrid(Axes& axes) {  // GridHelperRectlinear.get_gridlines
    if (curved) return grid->setSegments(curved->gridLines(axes, gridAxis));
    std::vector<std::vector<std::array<double, 2>>> lines;
    if (gridAxis != "y") {
        const auto y = axes.yaxis->viewInterval();
        std::vector<double> locs;
        if (gridWhich != "minor") locs = axes.xaxis->majorTickLocs();
        if (gridWhich != "major")
            for (const double v : axes.xaxis->minorTickLocs(true)) locs.push_back(v);
        for (const double v : locs) lines.push_back({{v, y[0]}, {v, y[1]}});
    }
    if (gridAxis != "x") {
        const auto x = axes.xaxis->viewInterval();
        std::vector<double> locs;
        if (axes.yaxis->tickSwitches(true).gridOn) locs = axes.yaxis->majorTickLocs();
        if (axes.yaxis->tickSwitches(false).gridOn)
            for (const double v : axes.yaxis->minorTickLocs(true)) locs.push_back(v);
        for (const double v : locs) lines.push_back({{x[0], v}, {x[1], v}});
    }
    grid->setSegments(lines);
}

void toggleAxisline(Axes& axes, bool on) {
    axes.axisLines->on = on;
    for (auto& s : axes.spines) s->visible = !on;
    for (auto& s : axes.extraSpines) s->visible = !on;
    axes.xaxis->visible = axes.yaxis->visible = !on;
}

AxisArtist* newFixedAxis(Axes& axes, const std::string& side, std::optional<std::array<double, 2>> offset) {
    AxisLines& lines = *axes.axisLines;
    if (!lines.curved) {
        lines.own.push_back(std::make_unique<AxisArtist>(axes.rc(), axes, fixedAxisHelper(side), offset, side));
        return lines.own.back().get();
    }
    return newFixedAxis(axes, lines.curved, side, std::nullopt, side);  // (without the offset)
}

AxisArtist* newFixedAxis(Axes& axes, CurvedGridPtr grid, const std::string& side, std::optional<int> nthTicks, const std::string& direction) {
    AxisLines& lines = *axes.axisLines;
    lines.own.push_back(std::make_unique<AxisArtist>(axes.rc(), axes, curvedFixedHelper(grid, side, nthTicks), std::nullopt, direction));
    AxisArtist* made = lines.own.back().get();
    if (grid->range) made->line().clipOn = true, made->line().clipBox = axes.bbox;
    return made;
}

AxisArtist* newFloatingAxis(Axes& axes, int nth, double value, const std::string& side) {
    if (axes.axisLines->curved) return newFloatingAxis(axes, axes.axisLines->curved, nth, value);
    axes.axisLines->own.push_back(std::make_unique<AxisArtist>(axes.rc(), axes, floatingAxisHelper(nth, value), std::nullopt, side));
    AxisArtist* made = axes.axisLines->own.back().get();
    made->line().clipOn = true, made->line().clipBox = axes.bbox;
    return made;
}

AxisArtist* newFloatingAxis(Axes& axes, CurvedGridPtr grid, int nth, double value) {  // (of the direction of a bottom one, whatever is asked)
    axes.axisLines->own.push_back(std::make_unique<AxisArtist>(axes.rc(), axes, curvedFloatingHelper(std::move(grid), nth, value), std::nullopt, "bottom"));
    AxisArtist* made = axes.axisLines->own.back().get();
    made->line().clipOn = true, made->line().clipBox = axes.bbox;
    return made;
}

void clearAxisLines(Axes& axes) {
    const std::shared_ptr<AxisLines> old = axes.axisLines;
    axes.clearedLines.push_back(old);  // (the calls after this one may still name its axes)
    if (old->plainPatch) axes.detached.push_back(std::exchange(axes.patch, std::move(old->plainPatch)));
    axes.clear();
    // toggle_axisline is of the constructor, and so is the aspect of a FloatingAxes: both stay as they are
    const auto aspect = axes.aspect;
    const bool xShown = axes.xaxis->visible, yShown = axes.yaxis->visible;
    std::vector<bool> spines;
    for (const auto& s : axes.spines) spines.push_back(s->visible);
    makeAxisLines(axes, old->zero, old->curved);
    axes.axisLines->on = old->on;
    axes.xaxis->visible = xShown, axes.yaxis->visible = yShown;
    for (std::size_t i = 0; i < spines.size(); ++i) axes.spines[i]->visible = spines[i];
    if (old->curved && old->curved->range) makeFloating(axes);
    axes.aspect = aspect;
}

void makeFloating(Axes& axes) {
    const CurvedGrid& grid = *axes.axisLines->curved;
    const auto r = *grid.range;
    Path path = Path::make({r[0], r[1], r[2], r[1], r[2], r[3], r[0], r[3], r[0], r[1]}, {MOVETO, LINETO, LINETO, LINETO, CLOSEPOLY}, axes.rc());
    path.interpolationSteps = 100;
    auto patch = std::make_unique<PathPatch>(axes.rc(), path);
    patch->setFacecolor(axes.rc().text("axes.facecolor"));
    patch->setEdgecolor("none");
    patch->setLinewidth(0.0);
    patch->zorder = axes.patch->zorder;
    patch->transform = transforms::compose(grid.finder.transform, axes.transData), patch->transformSet = true;
    axes.clipToPatch(*patch);  // (the box of the patch it takes the place of)
    axes.clipToPatch(*axes.axisLines->grid);
    axes.axisLines->plainPatch = std::move(axes.patch);
    axes.patch = std::move(patch);
    // adjust_axes_lim
    Path placed = transformPathNonAffine(path, *grid.finder.transform);
    std::vector<double> v = *placed.vertices;
    for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
        const auto p = transforms::apply(grid.finder.transform->matrix(), v[i], v[i + 1]);
        v[i] = p[0], v[i + 1] = p[1];
    }
    placed.vertices = std::make_shared<std::vector<double>>(std::move(v));
    const auto b = pathExtents(placed);
    const double width = b[2] - b[0], height = b[3] - b[1], dw = (1.02 * width - width) / 2.0, dh = (1.02 * height - height) / 2.0;
    axes.xaxis->setLim(b[0] - dw, b[2] + dw, false);
    axes.yaxis->setLim(b[1] - dh, b[3] + dh, false);
    axes.aspect = 1.0;
}

void makeAxisLines(Axes& axes, bool zero, std::shared_ptr<const CurvedGrid> curved) {
    const rc::Params& rc = axes.rc();
    axes.axisLines = std::make_shared<AxisLines>();
    AxisLines& lines = *axes.axisLines;
    lines.curved = std::move(curved), lines.zero = zero;
    lines.grid = std::make_unique<LineCollection>(rc, std::vector<std::vector<std::array<double, 2>>>{});
    lines.grid->setEdgecolor(ColorArg::of(colors::Spec(rc.text("grid.color"))));
    lines.grid->setLinestyles({rc.text("grid.linestyle")});
    lines.grid->setLinewidths({rc.number("grid.linewidth")});
    lines.grid->zorder = 2;
    lines.grid->groupName = "GridlinesCollection";
    lines.grid->transform = axes.transData, lines.grid->transformSet = true;
    lines.grid->axes = &axes, lines.grid->figure = &axes.figure;
    axes.clipToPatch(*lines.grid);
    // (clear: grid(False), then as the rcParams say)
    lines.grid->visible = rc.boolean("axes.grid");
    lines.gridWhich = rc.text("axes.grid.which"), lines.gridAxis = rc.text("axes.grid.axis");
    for (const char* side : {"bottom", "top", "left", "right"}) lines.named.emplace_back(side, newFixedAxis(axes, side, std::nullopt));
    for (const char* side : {"top", "right"}) lines.find(side)->toggle(std::nullopt, std::nullopt, false, false);
    if (zero) {
        lines.named.emplace_back("xzero", newFloatingAxis(axes, 0, 0.0, "bottom"));
        lines.named.emplace_back("yzero", newFloatingAxis(axes, 1, 0.0, "left"));
        for (const char* name : {"xzero", "yzero"}) axes.clipToPatch(lines.find(name)->line()), lines.find(name)->visible = false;
    }
    toggleAxisline(axes, true);
}

}  // namespace calculate_plot::engine
