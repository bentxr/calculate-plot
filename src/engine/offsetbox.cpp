// Derived from Matplotlib 3.11.2: lib/matplotlib/offsetbox.py (OffsetBox, HPacker, VPacker, PaddedBox, DrawingArea,
// TextArea, AuxTransformBox, AnchoredOffsetbox, AnchoredText, OffsetImage, AnnotationBbox and their helpers) and
// lib/matplotlib/image.py (BboxImage).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/offsetbox.hpp"

#include "engine/axes.hpp"
#include "engine/collections.hpp"
#include "engine/figure.hpp"
#include "rc/rc_params.hpp"
#include "support/raised.hpp"

#include <algorithm>

namespace calculate_plot::engine {

namespace {

using transforms::Affine2D;
using transforms::Bbox;

Bbox fromBounds(double x0, double y0, double w, double h) { return Bbox({x0, y0, x0 + w, y0 + h}); }
Bbox padded(const Bbox& b, double px, double py) {
    const auto p = b.points();
    return Bbox({p[0] - px, p[1] - py, p[2] + px, p[3] + py});
}
Bbox padded(const Bbox& b, double pad) { return padded(b, pad, pad); }
double pyMax(double a, double b) { return b > a ? b : a; }

void moveTo(Affine2D& t, double x, double y) {
    t = Affine2D();
    t.translate(x, y);
}

// _get_aligned_offsets(yspans, height, align)
std::pair<std::array<double, 2>, std::vector<double>> alignedOffsets(const std::vector<std::array<double, 2>>& spans,
                                                                    const std::optional<double>& given, const std::string& align) {
    std::vector<double> offsets;
    if (align == "baseline") {
        double lo = spans[0][0], hi = spans[0][1];
        for (const auto& s : spans) lo = s[0] < lo ? s[0] : lo, hi = s[1] > hi ? s[1] : hi;
        offsets.assign(spans.size(), 0.0);
        return {{lo, hi}, offsets};
    }
    double height = spans[0][1] - spans[0][0];
    for (const auto& s : spans) height = pyMax(height, s[1] - s[0]);
    if (given) height = *given;
    for (const auto& s : spans) {
        if (align == "left" || align == "bottom") offsets.push_back(-s[0]);
        else if (align == "right" || align == "top") offsets.push_back(height - s[1]);
        else offsets.push_back((height - (s[1] - s[0])) * .5 - s[0]);  // center
    }
    return {{0.0, height}, offsets};
}

// _get_packed_offsets(widths, total, sep, mode)
std::pair<double, std::vector<double>> packedOffsets(const std::vector<double>& widths, std::optional<double> total, double sep,
                                                     const std::string& mode) {
    const double n = double(widths.size());
    std::vector<double> offsets;
    if (mode == "equal") {
        double widest = widths[0];
        for (double w : widths) widest = pyMax(widest, w);
        if (!total) total = (widest + sep) * n;
        else sep = *total / n - widest;
        for (std::size_t i = 0; i < widths.size(); ++i) offsets.push_back((widest + sep) * double(i));
        return {*total, offsets};
    }
    if (mode == "expand") {
        if (!total) total = 1;
        double sum = 0;
        for (double w : widths) sum += w;
        sep = widths.size() > 1 ? (*total - sum) / (n - 1) : 0;
    }
    double acc = 0;  // np.cumsum([0] + [w + sep ...])
    for (double w : widths) {
        offsets.push_back(acc);
        acc += w + sep;
    }
    return {total ? *total : acc - sep, offsets};
}

// get_window_extent of an artist in a box
std::optional<Bbox> extentOf(Artist& a, Renderer& renderer) {
    if (auto* p = dynamic_cast<Patch*>(&a)) return p->windowExtent();
    if (auto* t = dynamic_cast<Text*>(&a)) return t->windowExtent(renderer);
    if (auto* c = dynamic_cast<Collection*>(&a)) return Bbox(c->dataLim(std::make_shared<transforms::IdentityTransform>()).points);
    if (auto* o = dynamic_cast<OffsetBox*>(&a)) return o->windowExtent(renderer);
    renderer.unsupported("this artist in an AuxTransformBox is not supported yet");
    return std::nullopt;
}

// the frame of a box: a FancyBboxPatch in pixels, white with a black edge
std::unique_ptr<FancyBboxPatch> frameOf(const rc::Params& rc, double mutationScale, bool visible, const StyleArgs& style) {
    auto patch = std::make_unique<FancyBboxPatch>(rc);
    patch->setBounds(0, 0, 1, 1);
    patch->setEdgecolor(colors::Spec("k"));
    patch->setFacecolor(colors::Spec("w"));
    patch->mutationScale = mutationScale;
    patch->snap = true;
    patch->visible = visible;
    BoxStyle::make("square", style, &patch->boxStyle, nullptr);
    return patch;
}

void setBounds(FancyBboxPatch& patch, const Bbox& box) {
    const auto p = box.points();
    patch.setBounds(p[0], p[1], p[2] - p[0], p[3] - p[1]);
}

}  // namespace

int anchoredCode(const std::string& loc) {
    static const char* const codes[] = {"upper right", "upper left",   "lower left",   "lower right",  "right",
                                        "center left", "center right", "lower center", "upper center", "center"};
    for (int i = 0; i < 10; ++i)
        if (loc == codes[i]) return i + 1;
    return 0;
}

std::array<double, 2> anchoredBbox(int loc, const Bbox& box, const Bbox& parent, double padX, double padY) {
    // "NE", "NW", "SW", "SE", "E", "W", "E", "S", "N", "C"
    static const double coefs[11][2] = {{0, 0},   {1.0, 1.0}, {0, 1.0}, {0, 0},     {1.0, 0},  {1.0, 0.5},
                                        {0, 0.5}, {1.0, 0.5}, {0.5, 0}, {0.5, 1.0}, {0.5, 0.5}};
    const auto [l, b, w, h] = padded(parent, -padX, -padY).bounds();
    const auto [L, B, W, H] = box.bounds();
    const auto p = box.points();
    return {p[0] + ((l + coefs[loc][0] * (w - W)) - L), p[1] + ((b + coefs[loc][1] * (h - H)) - B)};
}

Bbox OffsetBox::windowExtent(Renderer& renderer) {
    const Bbox b = bbox(renderer);
    const auto o = offset(b, renderer);
    const auto p = b.points();
    return Bbox({p[0] + o[0], p[1] + o[1], p[2] + o[0], p[3] + o[1]});
}

// --- TextArea --------------------------------------------------------------------------------------

TextArea::TextArea(const rc::Params& rc, const std::string& s, bool multiline)
    : OffsetBox(rc), text(rc, 0, 0, s), multilinebaseline(multiline), offsetTransform_(std::make_shared<Affine2D>()),
      baselineTransform_(std::make_shared<Affine2D>()) {
    children_ = {&text};
    takeTransform();
}

TextArea::TextArea(const rc::Params& rc, const Figure& f, const std::string& s, bool multiline) : TextArea(rc, s, multiline) {
    text.figure = &f;
}

void TextArea::takeTransform() {
    text.transform = transforms::compose(offsetTransform_, baselineTransform_);
    text.transformSet = true;
}

void TextArea::place(Axes* ax, Figure& f) {
    OffsetBox::place(ax, f);
    text.figure = &f.root();
}

Bbox TextArea::bbox(Renderer& renderer) {
    const FontSpec spec{text::findFontsByProps(text.font, renderer.rc()), text.font.size, text.font};
    const TextMetrics lp = renderer.textWidthHeightDescent("lp", spec, false);
    const double hLp = lp.height, dLp = lp.descent;
    const Text::Layout layout = text.layout(renderer);
    double lastDescent = layout.lines.back().descent;
    const double w = layout.bbox.width();
    double h = layout.bbox.height();
    *baselineTransform_ = Affine2D();
    if (layout.lines.size() > 1 && multilinebaseline) {
        const double ydNew = 0.5 * h - 0.5 * (hLp - dLp);
        baselineTransform_->translate(0, lastDescent - ydNew);
        lastDescent = ydNew;
    } else {  // single line
        const double hd = pyMax(hLp - dLp, h - lastDescent);
        h = hd + lastDescent;
    }
    const std::string& ha = text.horizontalAlignment;
    const double x0 = ha == "left" ? 0 : ha == "center" ? -w / 2 : -w;
    return fromBounds(x0, -lastDescent, w, h);
}

void TextArea::setOffset(double x, double y) {
    OffsetBox::setOffset(x, y);
    moveTo(*offsetTransform_, x, y);
}

// --- DrawingArea, AuxTransformBox --------------------------------------------------------------------

DrawingArea::DrawingArea(const rc::Params& rc, double w, double h, double xd, double yd)
    : OffsetBox(rc), xdescent(xd), ydescent(yd), offsetTransform_(std::make_shared<Affine2D>()), dpiTransform_(std::make_shared<Affine2D>()) {
    width = w, height = h;
}

transforms::TransformPtr DrawingArea::area() const { return transforms::compose(dpiTransform_, offsetTransform_); }

void DrawingArea::addArtist(std::unique_ptr<Artist> artist) {
    children_.push_back(artist.get());
    own_.push_back(std::move(artist));
}

void DrawingArea::add(Artist& artist) {
    children_.push_back(&artist);
    if (!artist.transformSet) artist.transform = area(), artist.transformSet = true;
}

Bbox DrawingArea::bbox(Renderer& renderer) {
    const double dpiCor = renderer.pointsToPixels(1.);
    return fromBounds(-xdescent * dpiCor, -ydescent * dpiCor, *width * dpiCor, *height * dpiCor);
}

void DrawingArea::setOffset(double x, double y) {
    OffsetBox::setOffset(x, y);
    moveTo(*offsetTransform_, x, y);
}

void DrawingArea::draw(Renderer& renderer) {
    const double dpiCor = renderer.pointsToPixels(1.);
    *dpiTransform_ = Affine2D();
    dpiTransform_->scale(dpiCor);
    std::optional<ClipPath> clip;  // (one for all, so that the PDF backend sees the same)
    if (clipChildren) clip = ClipPath{Path::make({0, 0, 0, *height, *width, *height, *width, 0}, {}, rc_), area()};
    for (Artist* c : children_) {
        if (clip && !c->clipBox && !c->clipPath) c->clipPath = clip;
        c->draw(renderer);
    }
}

AuxTransformBox::AuxTransformBox(const rc::Params& rc, transforms::TransformPtr aux)
    : OffsetBox(rc), aux_(std::move(aux)), refTransform_(std::make_shared<Affine2D>()), offsetTransform_(std::make_shared<Affine2D>()) {}

transforms::TransformPtr AuxTransformBox::area() const {
    return transforms::compose(transforms::compose(aux_, refTransform_), offsetTransform_);
}

void AuxTransformBox::add(Artist& artist) {
    children_.push_back(&artist);
    artist.transform = area(), artist.transformSet = true;
}

Bbox AuxTransformBox::bbox(Renderer& renderer) {
    const Affine2D offset = *offsetTransform_;
    *refTransform_ = Affine2D();
    *offsetTransform_ = Affine2D();
    std::vector<Bbox> boxes;
    for (Artist* c : children_)
        if (const auto b = extentOf(*c, renderer)) boxes.push_back(*b);
    if (boxes.empty()) return support::noteRaised("'bboxes' cannot be empty"), Bbox({0, 0, 0, 0});  // Bbox.union
    const auto u = transforms::unionOf(boxes).points();
    refTransform_->translate(-u[0], -u[1]);
    *offsetTransform_ = offset;
    return fromBounds(0, 0, u[2] - u[0], u[3] - u[1]);
}

void AuxTransformBox::setOffset(double x, double y) {
    OffsetBox::setOffset(x, y);
    moveTo(*offsetTransform_, x, y);
}

void AuxTransformBox::draw(Renderer& renderer) {
    for (Artist* c : children_) c->draw(renderer);
}

// --- HPacker, VPacker, PaddedBox ---------------------------------------------------------------------

Packer::Packer(const rc::Params& rc, bool vertical, double pad, double sep, std::string align, std::vector<Artist*> children)
    : OffsetBox(rc), vertical_(vertical), pad_(pad), sep_(sep), align_(std::move(align)) {
    children_ = std::move(children);
}

std::pair<Bbox, std::vector<std::array<double, 2>>> Packer::bboxAndChildOffsets(Renderer& renderer) {
    const double dpicor = renderer.pointsToPixels(1.);
    const double pad = pad_ * dpicor, sep = sep_ * dpicor;
    std::vector<Bbox> bboxes;
    for (Artist* c : children_) {
        if (!c->visible) continue;
        if (auto* p = dynamic_cast<Packer*>(c); p && vertical_ && width && p->mode == "expand") p->width = width;
        bboxes.push_back(static_cast<OffsetBox*>(c)->bbox(renderer));
    }
    std::vector<std::array<double, 2>> offsets, spans;
    std::vector<double> lengths;
    if (bboxes.empty()) {
        if (vertical_) support::noteRaised("max() iterable argument is empty");
        return {padded(fromBounds(0, 0, 0, 0), pad), {}};
    }
    for (const auto& b : bboxes) {
        const auto p = b.points();
        spans.push_back(vertical_ ? std::array<double, 2>{p[0], p[2]} : std::array<double, 2>{p[1], p[3]});
        lengths.push_back(vertical_ ? b.height() : b.width());
    }
    if (!vertical_) {  // HPacker
        const auto [yspan, yoffsets] = alignedOffsets(spans, height, align_);
        auto [total, xoffsets] = packedOffsets(lengths, width, sep, mode);
        const double x0 = bboxes[0].points()[0];
        for (std::size_t i = 0; i < xoffsets.size(); ++i) xoffsets[i] -= (bboxes[i].points()[0] - x0);
        for (std::size_t i = 0; i < xoffsets.size(); ++i) offsets.push_back({xoffsets[i], yoffsets[i]});
        return {padded(fromBounds(x0, yspan[0], total, yspan[1] - yspan[0]), pad), offsets};
    }
    const auto [xspan, xoffsets] = alignedOffsets(spans, width, align_);
    auto [total, yoffsets] = packedOffsets(lengths, height, sep, mode);
    for (std::size_t i = 0; i < yoffsets.size(); ++i) yoffsets[i] = total - (yoffsets[i] + bboxes[i].points()[3]);
    const double ydescent = yoffsets[0];
    for (double& y : yoffsets) y = y - ydescent;
    for (std::size_t i = 0; i < xoffsets.size(); ++i) offsets.push_back({xoffsets[i], yoffsets[i]});
    return {padded(fromBounds(xspan[0], -ydescent, xspan[1] - xspan[0], total), pad), offsets};
}

std::array<double, 2> Packer::offset(const Bbox& b, Renderer& renderer) {
    if (offsetFunction) {
        const auto p = b.points();
        return offsetFunction(b.width(), b.height(), -p[0], -p[1], renderer);
    }
    return offset_;
}

void Packer::draw(Renderer& renderer) {
    const auto [b, offsets] = bboxAndChildOffsets(renderer);
    const auto o = offset(b, renderer);
    std::size_t i = 0;
    for (Artist* c : children_) {
        if (!c->visible) continue;
        static_cast<OffsetBox*>(c)->setOffset(o[0] + offsets[i][0], o[1] + offsets[i][1]);
        c->draw(renderer);
        ++i;
    }
}

PaddedBox::PaddedBox(const rc::Params& rc, OffsetBox& child, double pad, bool drawFrame)
    : OffsetBox(rc), patch(frameOf(rc, 1, drawFrame, {{"pad", 0.0}})), pad_(pad) {
    children_ = {&child};
}

Bbox PaddedBox::bbox(Renderer& renderer) {
    return padded(static_cast<OffsetBox*>(children_[0])->bbox(renderer), pad_ * renderer.pointsToPixels(1.));
}

void PaddedBox::draw(Renderer& renderer) {
    const auto o = offset(bbox(renderer), renderer);
    auto* child = static_cast<OffsetBox*>(children_[0]);
    if (child->visible) child->setOffset(o[0] + 0, o[1] + 0);
    setBounds(*patch, windowExtent(renderer));
    patch->draw(renderer);
    if (child->visible) child->draw(renderer);
}

// --- OffsetImage -------------------------------------------------------------------------------------

OffsetImage::OffsetImage(const rc::Params& rc) : OffsetBox(rc), image(rc, *this) { children_ = {&image}; }

Bbox OffsetImage::bbox(Renderer& renderer) {
    const double cor = dpiCor ? renderer.pointsToPixels(1.) : 1.;
    return fromBounds(0, 0, cor * image.data().cols * zoom, cor * image.data().rows * zoom);
}

std::optional<ImageBase::Made> OffsetImage::Image::makeImage(Renderer& renderer, double magnification, bool unsampled) {
    const double w = renderer.width(), h = renderer.height();
    const auto out = box_.windowExtent(renderer).points();
    transform = std::make_shared<transforms::BboxTransformTo>(std::make_shared<Bbox>(std::array<double, 4>{0, 0, w, h}));
    transformSet = true;
    return makeImageFrom(renderer, {out[0] / w, out[1] / h, out[2] / w, out[3] / h}, out, {0, 0, w, h}, magnification, unsampled, true);
}

// --- AnchoredOffsetbox -------------------------------------------------------------------------------

AnchoredOffsetbox::AnchoredOffsetbox(const rc::Params& rc, int l, bool frameon, double fontsize)
    : OffsetBox(rc), loc(l), patch(frameOf(rc, fontsize, frameon, {{"pad", 0.0}})), fontsize_(fontsize) {
    zorder = 5;
}

void AnchoredOffsetbox::place(Axes* ax, Figure& f) {
    OffsetBox::place(ax, f);
    if (text) text->place(ax, f);
}

Bbox AnchoredOffsetbox::bbox(Renderer& renderer) {
    return padded(child().bbox(renderer), pad * renderer.pointsToPixels(fontsize()));
}

std::array<double, 2> AnchoredOffsetbox::offset(const Bbox& b, Renderer& renderer) {
    const double size = renderer.pointsToPixels(fontsize());
    Bbox parent({0, 0, 0, 0});
    if (anchor) {
        const auto& a = *anchor;
        parent = fromBounds(a[0], a[1], a[2], a[3]);
        if (anchorTransform) parent = Bbox(transforms::TransformedBbox(std::make_shared<Bbox>(parent), anchorTransform).points());
    } else {
        parent = Bbox(axes->bbox->points());
    }
    const auto p = b.points();
    const auto at = anchoredBbox(loc, fromBounds(0, 0, p[2] - p[0], p[3] - p[1]), parent, borderpad[0] * size, borderpad[1] * size);
    return {at[0] - p[0], at[1] - p[1]};
}

void AnchoredOffsetbox::draw(Renderer& renderer) {
    if (!visible) return;
    setBounds(*patch, windowExtent(renderer));
    if (const double size = renderer.pointsToPixels(fontsize()); size != 0) patch->mutationScale = size;
    patch->draw(renderer);
    const auto o = offset(bbox(renderer), renderer);
    child().setOffset(o[0], o[1]);
    child().draw(renderer);
}

// --- AnnotationBbox ----------------------------------------------------------------------------------

AnnotationBbox::AnnotationBbox(const rc::Params& rc, OffsetBox& box, std::array<double, 2> xy, std::array<double, 2> xybox,
                               AnnotationCoords xycoords, AnnotationCoords boxcoords, std::optional<bool> clip, bool frameon,
                               double pad, double size)
    : Artist(rc), AnnotationBase(nullptr, nullptr, xy, std::move(xycoords), clip), fontsize(size),
      patch(frameOf(rc, size, frameon, {{"pad", pad}})), box_(box), xybox_(xybox), boxcoords_(std::move(boxcoords)) {
    zorder = 3;
}

bool AnnotationBbox::needsAxes() const {
    if (clip_ && *clip_) return true;
    for (const AnnotationCoords* c : {&xycoords_, &boxcoords_})
        for (const AnnotationCoords::One& one : c->parts)
            if (one.name == "data" || one.name == "polar" || one.name.rfind("axes", 0) == 0) return true;
    return false;
}

void AnnotationBbox::setArrow(std::unique_ptr<FancyArrowPatch> arrow, std::array<double, 2> relpos, std::optional<double> mutationScale,
                              bool patchAGiven, bool placed) {
    arrow_ = std::move(arrow);
    relpos_ = relpos, arrowScale_ = mutationScale, patchAGiven_ = patchAGiven, arrowPlaced_ = placed;
}

void AnnotationBbox::updatePositions(Renderer& renderer) {
    const auto o = coordsTransform(renderer, boxcoords_)->transform(xybox_[0], xybox_[1]);
    const Bbox inside = box_.bbox(renderer);
    const auto p = inside.points();
    box_.setOffset(o[0] - alignment[0] * inside.width() - p[0], o[1] - alignment[1] * inside.height() - p[1]);
    const Bbox outside = box_.windowExtent(renderer);
    const auto q = outside.points();
    setBounds(*patch, outside);
    patch->mutationScale = renderer.pointsToPixels(fontsize);
    if (!arrow_ || !arrowPlaced_) return;
    const auto end = positionXY(renderer);
    arrow_->setPositions({q[0] + (q[2] - q[0]) * relpos_[0], q[1] + (q[3] - q[1]) * relpos_[1]}, {end[0], end[1]});
    arrow_->mutationScale = arrowScale_ ? renderer.pointsToPixels(*arrowScale_) : patch->mutationScale;
    if (patchAGiven_) return;  // (the arrow's own)
    const FancyBboxPatch* frame = patch.get();
    arrow_->patchA = [frame](const bezier::Point& at) { return frame->containsPoint(at[0], at[1]); };
}

void AnnotationBbox::draw(Renderer& renderer) {
    if (!visible || !checkXY(renderer)) return;
    renderer.openGroup("AnnotationBbox", gid);
    updatePositions(renderer);
    if (arrow_) arrow_->draw(renderer);
    patch->draw(renderer);
    box_.draw(renderer);
    renderer.closeGroup("AnnotationBbox");
}

Bbox AnnotationBbox::windowExtent(Renderer& renderer) {
    updatePositions(renderer);
    std::vector<Bbox> boxes = {box_.windowExtent(renderer), patch->windowExtent()};
    if (arrow_) boxes.push_back(arrow_->windowExtent());
    return transforms::unionOf(boxes);
}

}  // namespace calculate_plot::engine
