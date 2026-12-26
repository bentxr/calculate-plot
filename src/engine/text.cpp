// Derived from Matplotlib 3.11.2: lib/matplotlib/text.py (Text: layout, drawing, window extent).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/text.hpp"

#include "engine/path_effects.hpp"

#include "engine/figure.hpp"
#include "rc/rc_params.hpp"
#include "support/pynum.hpp"
#include "text/text_render.h"

#include <cmath>
#include <utility>

namespace calculate_plot::engine {

namespace {

constexpr double kPi = 3.141592653589793;

// Python's max(a, b) and min(a, b): the first argument unless the second is strictly beyond it.
double pyMax(double a, double b) { return b > a ? b : a; }
double pyMin(double a, double b) { return b < a ? b : a; }

// _rotate_point
std::pair<double, double> rotatePoint(double angle, double x, double y) {
    if (angle == 0) return {x, y};
    const double rad = angle * (kPi / 180.0);  // math.radians
    const double c = std::cos(rad), s = std::sin(rad);
    return {c * x - s * y, s * x + c * y};
}

std::vector<std::string> splitLines(const std::string& s) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (;;) {
        const std::size_t end = s.find('\n', start);
        lines.push_back(s.substr(start, end == std::string::npos ? std::string::npos : end - start));
        if (end == std::string::npos) return lines;
        start = end + 1;
    }
}


std::string replaceAll(std::string s, const std::string& from, const std::string& to) {
    for (std::size_t at = s.find(from); at != std::string::npos; at = s.find(from, at + to.size()))
        s.replace(at, from.size(), to);
    return s;
}

}  // namespace

// cbook.is_math_text: an even, non-zero number of unescaped dollar signs.
bool isMathText(const std::string& s) {
    long dollars = 0, escaped = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '$') ++dollars;
        if (s[i] == '\\' && i + 1 < s.size() && s[i + 1] == '$') ++escaped;
    }
    const long count = dollars - escaped;
    return count > 0 && count % 2 == 0;
}

Text::Text(const rc::Params& rc, double x0, double y0, std::string s)
    : Artist(rc),
      x(x0),
      y(y0),
      text(std::move(s)),
      font(text::FontProperties::defaults(rc)),
      antialiased(rc.boolean("text.antialiased")),
      parseMath(rc.boolean("text.parse_math")) {
    // set_language(None)
    if (const auto& l = rc.value("text.language"); l.isString()) language = text::Language{false, l.asString(), {}};
    zorder = 3;
    setColor(rc.text("text.color"));
}

double Text::rotation() const {
    return transformRotatesText ? support::divmod(transforms::transformAngle(*transform, rotation_, x, y), 360.0).second : rotation_;
}

void Text::setRotation(double degrees) { rotation_ = support::divmod(degrees, 360.0).second; }

void Text::setRotation(const std::string& name) { rotation_ = name == "vertical" ? 90.0 : 0.0; }

void Text::updateFrom(const Text& o) {
    pathEffects = o.pathEffects;
    visible = o.visible;
    alpha = o.alpha;
    clipBox = o.clipBox;
    clipOn = o.clipOn;
    clipPath = o.clipPath;
    color = o.color;
    multialignment = o.multialignment;
    verticalAlignment = o.verticalAlignment;
    horizontalAlignment = o.horizontalAlignment;
    font = o.font;
    rotation_ = o.rotation_;
    transformRotatesText = o.transformRotatesText;
    linespacing = o.linespacing;
    antialiased = o.antialiased;
}

void Text::setColor(const std::string& c) { color = *colors::toRgba(c, std::nullopt, rc_, nullptr); }

std::string Text::wrapped(Renderer& renderer) const {
    if (!wrap || !figure) return text;
    // _get_wrap_line_width: from the anchor to the figure's edges, along the text
    const std::array<double, 2> anchor = transform->transform(x, y);
    const double x0 = anchor[0], y0 = anchor[1];
    const auto box = figure->bbox->points();
    rotationMode = "anchor";
    const auto toEdge = [&](double angle) {  // _get_dist_to_box
        const auto cosine = [](double degrees) { return std::cos(degrees * (kPi / 180.0)); };
        double h1 = 0, h2 = 0;
        if (angle > 270) {
            const double quad = angle - 270;
            h1 = (y0 - box[1]) / cosine(quad), h2 = (box[2] - x0) / cosine(90 - quad);
        } else if (angle > 180) {
            const double quad = angle - 180;
            h1 = (x0 - box[0]) / cosine(quad), h2 = (y0 - box[1]) / cosine(90 - quad);
        } else if (angle > 90) {
            const double quad = angle - 90;
            h1 = (box[3] - y0) / cosine(quad), h2 = (x0 - box[0]) / cosine(90 - quad);
        } else {
            h1 = (box[2] - x0) / cosine(angle), h2 = (box[3] - y0) / cosine(90 - angle);
        }
        return h2 < h1 ? h2 : h1;  // min(h1, h2)
    };
    const double angle = rotation();
    const double left = toEdge(angle), right = toEdge(support::divmod(180 + angle, 360).second);
    const double width = horizontalAlignment == "left" ? left : horizontalAlignment == "right" ? right : 2 * (right < left ? right : left);
    const FontSpec spec{text::findFontsByProps(font, rc_), font.size, font};
    const auto tooWide = [&](const std::string& line) {  // (measured as it is written, whatever parse_math says)
        return std::ceil(line.empty() ? 0.0 : renderer.textWidthHeightDescent(line, spec, isMathText(line)).width) > width;
    };
    std::string out;
    bool first = true;
    const auto put = [&](const std::string& line) { out += (first ? "" : "\n") + line, first = false; };
    for (const std::string& given : splitLines(text)) {
        std::string line;
        bool empty = true;
        std::size_t at = 0;
        for (;;) {  // the words, split at each space
            const std::size_t end = given.find(' ', at);
            const std::string word = given.substr(at, end == std::string::npos ? std::string::npos : end - at);
            const std::string longer = empty ? word : line + " " + word;
            if (!empty && tooWide(longer)) put(line), line = word;
            else line = longer;
            empty = false;
            if (end == std::string::npos) break;
            at = end + 1;
        }
        put(line);
    }
    return out;
}

Text::Layout Text::layout(Renderer& renderer) const {
    // _preprocess_math
    const auto preprocess = [this](const std::string& line) -> std::pair<std::string, bool> {
        if (!parseMath) return {line, false};
        if (isMathText(line)) return {line, true};
        return {replaceAll(line, "\\$", "$"), false};
    };
    double thisx = 0.0, thisy = 0.0;
    const std::vector<std::string> lines = splitLines(wrapped(renderer));
    struct Wad {
        double w, a, d;
    };
    std::vector<Wad> wads;
    std::vector<double> xs, ys;
    const double dpi = figure ? figure->root().dpi : renderer.dpi();
    const FontSpec spec{text::findFontsByProps(font, rc_), font.size, font};

    // The font's own line metrics (OS/2, else hhea), scaled to the size at the figure's dpi.
    double minAscent = 0, minDescent = 0, lineGap = 0;
    std::string error;
    const auto metrics = text::fontHeightMetrics(renderer.fontCache(), spec.files, font.size, dpi, error);
    if (metrics) {
        lineGap = metrics->lineGap;
        minAscent = metrics->ascent;
        minDescent = metrics->descent;
    } else {
        const TextMetrics lp = renderer.textWidthHeightDescent("lp", spec, false);
        minDescent = lp.descent;
        minAscent = lp.height - lp.descent;
        lineGap = 0;
    }
    if (lines.size() == 1) lineGap = 0;

    double baseline = 0, d = 0;
    for (const std::string& line : lines) {
        const auto [clean, ismath] = preprocess(line);
        double w = 0, h = 0;
        d = 0;
        if (!clean.empty()) {
            const TextMetrics m = renderer.textWidthHeightDescent(clean, spec, ismath);
            w = m.width, h = m.height, d = m.descent;
        }
        double a = h - d;
        if (!linespacing) {
            a = pyMax(a, minAscent) + lineGap / 2;
            d = pyMax(d, minDescent) + lineGap / 2;
        } else {
            const double lineHeight = *linespacing * (minAscent + minDescent);
            const double leading = lineHeight - (a + d);
            a += leading / 2;
            d += leading / 2;
        }
        baseline = a - thisy;
        thisy -= a;
        wads.push_back({w, a, d});
        xs.push_back(thisx);
        ys.push_back(thisy);
        thisy -= d;
    }
    const double descent = d;

    double width = wads[0].w;
    for (const Wad& wad : wads) width = pyMax(width, wad.w);
    double xmin = 0, xmax = width, ymax = 0;
    double ymin = ys.back() - descent;

    const std::string malign = multialignment ? *multialignment : horizontalAlignment;
    std::vector<std::pair<double, double>> offsetLayout;
    for (std::size_t i = 0; i < lines.size(); ++i) {
        if (malign == "center") offsetLayout.push_back({xs[i] + width / 2 - wads[i].w / 2, ys[i]});
        else if (malign == "right") offsetLayout.push_back({xs[i] + width - wads[i].w, ys[i]});
        else offsetLayout.push_back({xs[i], ys[i]});
    }

    const std::pair<double, double> cornersHoriz[4] = {{xmin, ymin}, {xmin, ymax}, {xmax, ymax}, {xmax, ymin}};
    const double sizeW = xmax - xmin, sizeH = ymax - ymin;
    const double angle = rotation();
    std::pair<double, double> cornersRotated[4];
    for (int i = 0; i < 4; ++i) cornersRotated[i] = rotatePoint(angle, cornersHoriz[i].first, cornersHoriz[i].second);
    xmin = xmax = cornersRotated[0].first;
    ymin = ymax = cornersRotated[0].second;
    for (int i = 1; i < 4; ++i) {
        xmin = pyMin(xmin, cornersRotated[i].first), xmax = pyMax(xmax, cornersRotated[i].first);
        ymin = pyMin(ymin, cornersRotated[i].second), ymax = pyMax(ymax, cornersRotated[i].second);
    }
    const double widthRot = xmax - xmin, heightRot = ymax - ymin;

    std::string halign = horizontalAlignment, valign = verticalAlignment;
    double offsetx, offsety;
    if (rotationMode != "anchor") {
        if (rotationMode == "xtick") {  // _ha_for_angle
            const bool anchorAtBottom = verticalAlignment == "bottom";
            if (angle <= 10 || (85 <= angle && angle <= 95) || 350 <= angle || (170 <= angle && angle <= 190) ||
                (265 <= angle && angle <= 275))
                halign = "center";
            else if ((10 < angle && angle < 85) || (190 < angle && angle < 265))
                halign = anchorAtBottom ? "left" : "right";
            else
                halign = anchorAtBottom ? "right" : "left";
        } else if (rotationMode == "ytick") {  // _va_for_angle
            const bool anchorAtLeft = horizontalAlignment == "left";
            if (angle <= 10 || 350 <= angle || (170 <= angle && angle <= 190) || (80 <= angle && angle <= 100) ||
                (260 <= angle && angle <= 280))
                valign = "center";
            else if ((190 < angle && angle < 260) || (10 < angle && angle < 80))
                valign = anchorAtLeft ? "baseline" : "top";
            else
                valign = anchorAtLeft ? "top" : "baseline";
        }
        offsetx = halign == "left" ? xmin : halign == "right" ? xmax : (xmin + xmax) / 2;
        offsety = valign == "bottom"     ? ymin
                  : valign == "top"      ? ymax
                  : valign == "center"   ? (ymin + ymax) / 2
                  : valign == "baseline" ? ymin + descent
                                         : ymin + heightRot - baseline / 2;  // center_baseline
    } else {
        const double xmin1 = cornersHoriz[0].first, ymin1 = cornersHoriz[0].second;
        const double xmax1 = cornersHoriz[2].first, ymax1 = cornersHoriz[2].second;
        offsetx = halign == "left" ? xmin1 : halign == "right" ? xmax1 : (xmin1 + xmax1) / 2;
        offsety = valign == "bottom"     ? ymin1
                  : valign == "top"      ? ymax1
                  : valign == "center"   ? (ymin1 + ymax1) / 2
                  : valign == "baseline" ? ymax1 - baseline
                                         : ymax1 - baseline / 2;  // center_baseline
        std::tie(offsetx, offsety) = rotatePoint(angle, offsetx, offsety);
    }
    xmin -= offsetx;
    ymin -= offsety;

    Layout out;
    out.bbox = *transforms::Bbox::fromBounds(xmin, ymin, widthRot, heightRot);
    for (std::size_t i = 0; i < lines.size(); ++i) {
        const auto [rx, ry] = rotatePoint(angle, offsetLayout[i].first, offsetLayout[i].second);
        out.lines.push_back(Line{lines[i], wads[i].w, wads[i].a, wads[i].d, rx - offsetx, ry - offsety});
    }
    out.cornerX = cornersRotated[0].first - offsetx;
    out.cornerY = cornersRotated[0].second - offsety;
    out.boxWidth = sizeW;
    out.boxHeight = sizeH;
    return out;
}

transforms::Bbox Text::windowExtent(Renderer& renderer) {
    if (!visible) return transforms::Bbox({0, 0, 1, 1});  // Bbox.unit()
    const auto [tx, ty] = transform->transform(x, y);
    if (text.empty()) return transforms::Bbox({tx, ty, tx + 0.0, ty + 0.0});
    const auto b = layout(renderer).bbox.points();
    // Bbox.translated
    return transforms::Bbox({b[0] + tx, b[1] + ty, b[2] + tx, b[3] + ty});
}

void Text::updateBboxPositionSize(Renderer& renderer) {
    if (!bboxPatch) return;
    const auto [posx, posy] = transform->transform(x, y);
    const Layout l = layout(renderer);
    bboxPatch->setBounds(0., 0., l.boxWidth, l.boxHeight);
    auto t = std::make_shared<transforms::Affine2D>();
    t->rotateDeg(rotation()).translate(posx + l.cornerX, posy + l.cornerY);
    bboxPatch->transform = t;
    bboxPatch->mutationScale = renderer.pointsToPixels(font.size);
    // _update_clip_properties: the text's clipping
    bboxPatch->clipBox = clipBox;
    bboxPatch->clipPath = clipPath;
    bboxPatch->clipOn = clipOn;
}

void Text::draw(Renderer& renderer) {
    if (!visible || text.empty()) return;
    renderer.openGroup("text", gid);
    const Layout l = layout(renderer);
    const auto [posx, posy] = transform->transform(x, y);
    // (matplotlib returns here with the group it has opened left open: in an SVG it closes with
    // the enclosing one)
    if (!std::isfinite(posx) || !std::isfinite(posy)) return;
    const double canvash = renderer.height();
    if (bboxPatch) {
        updateBboxPositionSize(renderer);
        bboxPatch->draw(renderer);
    }
    GC gc = renderer.newGc();
    gc.setForeground(std::vector<double>(color.begin(), color.end()));
    gc.setAlpha(alpha);
    gc.url = url;
    gc.antialiased = antialiased;
    gc.snap = drawnSnap(renderer);
    setGcClip(gc);
    const double angle = rotation();
    const FontSpec spec{text::findFontsByProps(font, rc_), font.size, font};
    std::optional<PathEffectRenderer> effects;
    Renderer& drawn = throughEffects(pathEffects, renderer, effects);
    for (const Line& line : l.lines) {
        const bool single = l.lines.size() == 1;  // mtext
        double lx = line.x + posx;
        double ly = line.y + posy;
        if (renderer.flipy()) ly = canvash - ly;
        std::string clean = line.text;
        bool ismath = false;
        if (parseMath) {
            if (isMathText(clean)) ismath = true;
            else clean = replaceAll(clean, "\\$", "$");
        }
        TextOptions options;
        if (single) {
            options.features = features;
            options.language = language;
            options.anchor = TextOptions::Anchor{posx, posy, horizontalAlignment, rotationMode};
        }
        drawn.drawText(gc, lx, ly, clean, spec, angle, ismath, options);
    }
    renderer.closeGroup("text");
}

support::Formatted autoFormatStr(const std::string& fmt, double value, bool isInt) {
    const support::Formatted percent = support::percentFormat(fmt, value, isInt);
    if (percent.kind == support::Formatted::Raised &&
        (percent.text.rfind("TypeError", 0) == 0 || percent.text.rfind("ValueError", 0) == 0))
        return support::braceFormat(fmt, value, isInt);
    return percent;
}

}  // namespace calculate_plot::engine
