#include "render/pdf_replay.hpp"

#include "pdf/pdf_file.h"
#include "render/trace_reader.hpp"
#include "support/base64.hpp"
#include "support/json.hpp"

#include <algorithm>

#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::render {

namespace {

svg::PathData path(Reader& in, const Json& j) {
    svg::PathData p;
    if (j.isNull()) return p;
    auto vertices = std::make_shared<std::vector<double>>(in.numbers(in.field(j, "vertices")));
    if (vertices->size() % 2) in.fail("a path needs pairs of coordinates");
    p.vertices = vertices;
    const Json& c = in.field(j, "codes");
    if (!c.isNull()) {
        auto codes = std::make_shared<std::vector<unsigned char>>();
        if (!c.isArray() || c.size() != vertices->size() / 2) in.fail("a path needs one code per vertex");
        for (const Json& item : c.items()) codes->push_back(static_cast<unsigned char>(in.integer(item)));
        p.codes = codes;
    }
    p.simplify = in.boolean(in.field(j, "simplify"));
    p.threshold = in.number(in.field(j, "threshold"));
    return p;
}

svg::Affine affine(Reader& in, const Json& j) {
    svg::Affine a;
    if (j.isNull()) return a;
    const auto v = in.numbers(j, 6);
    a.sx = v[0], a.shx = v[1], a.tx = v[2], a.shy = v[3], a.sy = v[4], a.ty = v[5];
    return a;
}

std::optional<std::vector<double>> optionalNumbers(Reader& in, const Json& j) {
    if (j.isNull()) return std::nullopt;
    return in.numbers(j);
}

std::optional<long long> optionalInteger(Reader& in, const Json& j) {
    if (j.isNull()) return std::nullopt;
    return in.integer(j);
}

// A drawing call's graphics context, as record.py's pdf_gc writes it.
pdf::DrawGc graphicsContext(Reader& in, const Json& g) {
    pdf::DrawGc gc;
    pdf::GcState& s = gc.state;
    s.linewidth = in.number(in.field(g, "linewidth"));
    s.alpha = in.number(in.field(g, "alpha"));
    s.forcedAlpha = in.boolean(in.field(g, "forced_alpha"));
    if (auto rgb = optionalNumbers(in, in.field(g, "rgb"))) s.rgb = *rgb;
    else gc.rgbIsNone = true;
    s.capstyle = in.text(in.field(g, "capstyle"));
    s.joinstyle = in.text(in.field(g, "joinstyle"));
    const Json& dashes = in.field(g, "dashes");
    if (!dashes.isArray() || dashes.size() != 2) {
        in.fail("dashes must be [offset, pattern]");
    } else {
        s.dashOffset = in.number(dashes[0]);
        s.dashes = optionalNumbers(in, dashes[1]);
    }
    if (auto r = optionalNumbers(in, in.field(g, "cliprect"))) {
        if (r->size() != 4) in.fail("a clip rectangle needs 4 numbers");
        else s.cliprect = std::array<double, 4>{(*r)[0], (*r)[1], (*r)[2], (*r)[3]};
    }
    s.cliprectId = optionalInteger(in, in.field(g, "cliprect_id"));
    const Json& clip = in.field(g, "clippath");
    if (!clip.isNull()) {
        s.clippath = path(in, in.field(clip, "path"));
        s.clipTransform = affine(in, in.field(clip, "transform"));
    }
    s.clippathId = optionalInteger(in, in.field(g, "clippath_id"));
    if (s.cliprect.has_value() != s.cliprectId.has_value() || s.clippath.has_value() != s.clippathId.has_value())
        in.fail("a clip without its identity");
    const Json& hatch = in.field(g, "hatch_string");
    if (!hatch.isNull()) s.hatch = in.text(hatch);
    s.hatchColor = optionalNumbers(in, in.field(g, "hatch_color"));
    s.hatchLinewidth = in.number(in.field(g, "hatch_linewidth"));
    gc.hasHatchPath = !in.field(g, "hatch").isNull();
    s.hatchPath = path(in, in.field(g, "hatch"));
    if (auto sk = optionalNumbers(in, in.field(g, "sketch"))) {
        if (sk->size() != 3) in.fail("sketch parameters need 3 numbers");
        else gc.sketch = std::array<double, 3>{(*sk)[0], (*sk)[1], (*sk)[2]};
    }
    const Json& url = in.field(g, "url");
    if (!url.isNull()) gc.url = in.text(url);
    return gc;
}

std::vector<std::string> strings(Reader& in, const Json& j) {
    std::vector<std::string> out;
    if (!j.isArray()) in.fail("expected a list of strings");
    for (const Json& item : j.items()) out.push_back(in.text(item));
    return out;
}

// An array recorded as {"shape", "data"}, as rows of `width` numbers.
std::vector<std::vector<double>> rows(Reader& in, const Json& j, std::size_t width) {
    const auto data = in.numbers(in.field(j, "data"));
    std::vector<std::vector<double>> out;
    if (data.size() % width) {
        in.fail("an array does not have rows of " + std::to_string(width));
        return out;
    }
    for (std::size_t i = 0; i < data.size(); i += width) out.emplace_back(data.begin() + long(i), data.begin() + long(i + width));
    return out;
}

svg::RendererSVG::Collection collection(Reader& in, const Json& e) {
    svg::RendererSVG::Collection c;
    c.masterTransform = affine(in, in.field(e, "master_transform"));
    const Json& paths = in.field(e, "paths");
    if (!paths.isArray()) in.fail("expected a list of paths");
    for (const Json& p : paths.items()) c.paths.push_back(path(in, p));
    for (const auto& m : rows(in, in.field(e, "transforms"), 9)) {
        svg::Affine a;
        a.sx = m[0], a.shx = m[1], a.tx = m[2], a.shy = m[3], a.sy = m[4], a.ty = m[5];
        c.transforms.push_back(a);
    }
    for (const auto& o : rows(in, in.field(e, "offsets"), 2)) c.offsets.push_back({o[0], o[1]});
    c.offsetTransform = affine(in, in.field(e, "offset_transform"));
    c.facecolors = rows(in, in.field(e, "facecolors"), 4);
    c.edgecolors = rows(in, in.field(e, "edgecolors"), 4);
    c.hatchcolors = rows(in, in.field(e, "hatchcolors"), 4);
    c.linewidths = in.numbers(in.field(in.field(e, "linewidths"), "data"));
    const Json& dashes = in.field(e, "dashes");
    if (!dashes.isArray()) in.fail("expected a list of dashes");
    for (const Json& d : dashes.items()) {
        if (!d.isArray() || d.size() != 2) {
            in.fail("dashes must be [offset, pattern]");
            break;
        }
        c.linestyles.emplace_back(in.number(d[0]), optionalNumbers(in, d[1]));
    }
    for (double a : in.numbers(in.field(in.field(e, "antialiaseds"), "data"))) c.antialiaseds.push_back(a != 0);
    const Json& urls = in.field(e, "urls");
    if (!urls.isArray()) in.fail("expected a list of urls");
    for (const Json& u : urls.items()) c.urls.push_back(u.isNull() ? std::nullopt : std::optional<std::string>(in.text(u)));
    return c;
}

std::optional<std::vector<double>> face(Reader& in, const Json& j) {
    auto v = optionalNumbers(in, j);
    if (v && v->size() != 3 && v->size() != 4) in.fail("a colour must have 3 or 4 components");
    return v;
}

// _create_pdf_info_dict: the defaults (Creator, Producer, CreationDate) updated by the metadata,
// then the entries that are None dropped. calculate-plot writes no date (the bytes would change
// from run to run) and does not name matplotlib as the creator: the metadata must set those three.
pdf::Dict infoDict(Reader& in, const Json& metadata) {
    if (!metadata.isObject()) {
        in.fail("the metadata must be a dictionary");
        return {};
    }
    std::vector<std::pair<std::string, const Json*>> info{{"Creator", nullptr}, {"Producer", nullptr},
                                                          {"CreationDate", nullptr}};
    for (const auto& [key, value] : metadata.members()) {
        bool found = false;
        for (auto& entry : info)
            if (entry.first == key) entry.second = &value, found = true;
        if (!found) info.emplace_back(key, &value);
    }
    pdf::Dict out;
    for (const auto& [key, value] : info) {
        if (!value) {
            in.fail("the PDF metadata must set " + key + " (to a value or None)");
            return {};
        }
        if (value->isNull()) continue;
        if (key == "Trapped" && value->isString()) {
            out.emplace_back(key, pdf::reprName(value->asString()));
        } else if (value->isString()) {
            out.emplace_back(key, pdf::reprString(value->asString()));
        } else {
            in.fail("the PDF metadata " + key + " must be a string or None (dates are not supported)");
            return {};
        }
    }
    return out;
}

}  // namespace

PdfReplayResult replayPdfTrace(std::string_view traceJson, const std::string& fontDirectory) {
    PdfReplayResult result;
    support::JsonError jsonError;
    const auto trace = support::parseJson(traceJson, &jsonError);
    if (!trace || !trace->isObject()) {
        result.error = "the trace is not valid JSON: " + jsonError.message;
        return result;
    }
    Reader in;
    if (in.integer(in.field(*trace, "version")) != 1) in.fail("unsupported trace version");
    if (in.boolean(in.field(*trace, "use14corefonts"))) in.fail("pdf.use14corefonts is not supported");
    const long long compression = in.integer(in.field(*trace, "compression"));
    if (compression < 0 || compression > 9) in.fail("pdf.compression must be from 0 to 9");
    const bool inheritColor = in.boolean(in.field(*trace, "inheritcolor"));
    const Json& events = in.field(*trace, "events");
    if (!events.isArray() || events.size() == 0 || in.text(in.field(events[0], "op")) != "begin")
        in.fail("a trace starts with its 'begin' event");
    pdf::Dict info = infoDict(in, in.field(*trace, "metadata"));
    if (!in.error.empty()) {
        result.error = in.error;
        return result;
    }
    const Json& begin = events[0];
    const Json* recordedLocale = trace->find("locale");
    const std::string locale =
        recordedLocale && recordedLocale->isString() ? recordedLocale->asString() : text::kReferenceLocale;
    text::FontCache fonts(fontDirectory);
    pdf::PdfFile file(int(compression), info);
    file.fonts = &fonts;
    // print_pdf: the page, then the renderer
    file.newPage(in.number(in.field(begin, "width")), in.number(in.field(begin, "height")));
    pdf::RendererPdf r(file, in.number(in.field(begin, "image_dpi")), in.number(in.field(begin, "hatch_linewidth")),
                       inheritColor, locale);
    for (std::size_t i = 1; i < events.size() && in.error.empty() && r.error.empty(); ++i) {
        const Json& e = events[i];
        const std::string op = in.text(in.field(e, "op"));
        if (op == "draw_path") {
            pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            const svg::PathData p = path(in, in.field(e, "path"));
            const svg::Affine t = affine(in, in.field(e, "transform"));
            const auto f = face(in, in.field(e, "face"));
            if (in.error.empty()) r.drawPath(gc, p, t, f);
        } else if (op == "draw_markers") {
            pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            const auto mp = path(in, in.field(e, "marker_path"));
            const auto mt = affine(in, in.field(e, "marker_transform"));
            const auto p = path(in, in.field(e, "path"));
            const auto t = affine(in, in.field(e, "transform"));
            const auto f = face(in, in.field(e, "face"));
            if (in.error.empty()) r.drawMarkers(gc, mp, mt, p, t, f);
        } else if (op == "draw_image") {
            pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            const Json& image = in.field(e, "image");
            const Json& shape = in.field(image, "shape");
            std::string text = in.text(in.field(image, "base64"));
            text.erase(std::remove(text.begin(), text.end(), '\n'), text.end());
            const auto bytes = support::decodeBase64(text);
            if (!shape.isArray() || shape.size() != 3 || !bytes) {
                in.fail("bad image");
            } else {
                const int h = int(in.dimension(shape[0])), w = int(in.dimension(shape[1]));
                if (in.dimension(shape[2]) != 4 || bytes->size() != std::size_t(w) * h * 4) in.fail("bad image size");
                std::optional<svg::Affine> t;
                if (!in.field(e, "transform").isNull()) t = affine(in, in.field(e, "transform"));
                if (in.error.empty())
                    r.drawImage(gc, in.number(in.field(e, "x")), in.number(in.field(e, "y")), w, h,
                                std::vector<unsigned char>(bytes->begin(), bytes->end()), t);
            }
        } else if (op == "draw_text") {
            pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            if (in.integer(in.field(*trace, "fonttype")) != 3) in.fail("pdf.fonttype 42 is not supported yet");
            const std::string s = in.text(in.field(e, "s"));
            const double x = in.number(in.field(e, "x")), y = in.number(in.field(e, "y"));
            const double size = in.number(in.field(e, "size")), angle = in.number(in.field(e, "angle"));
            const Json& ismath = in.field(e, "ismath");
            if (ismath.isBool() && !ismath.asBool()) {
                const auto names = strings(in, in.field(e, "fonts"));
                std::optional<std::vector<std::string>> features;
                if (!in.field(e, "features").isNull()) features = strings(in, in.field(e, "features"));
                const auto language = in.language(in.field(e, "language"));
                if (in.error.empty()) r.drawText(gc, x, y, s, names, size, angle, features, language);
            } else if (ismath.isBool()) {
                const Json& math = in.field(e, "math");
                std::vector<pdf::RendererPdf::MathGlyph> glyphs;
                const Json& list = in.field(math, "glyphs");
                if (!list.isArray()) in.fail("expected a list of glyphs");
                for (const Json& g : list.items()) {
                    const long long c = in.integer(in.field(g, "char")), index = in.integer(in.field(g, "index"));
                    if (c < 0 || c > 0x10FFFF || index < 0 || index > 0xFFFF) in.fail("bad glyph");
                    glyphs.push_back({in.text(in.field(g, "font")), in.number(in.field(g, "size")), char32_t(c),
                                      unsigned(index), in.number(in.field(g, "ox")), in.number(in.field(g, "oy"))});
                }
                std::vector<std::array<double, 4>> rects;
                const Json& rectList = in.field(math, "rects");
                if (!rectList.isArray()) in.fail("expected a list of rectangles");
                for (const Json& rect : rectList.items()) {
                    const auto v = in.numbers(rect, 4);
                    rects.push_back({v[0], v[1], v[2], v[3]});
                }
                if (in.error.empty()) r.drawMathtext(gc, x, y, angle, glyphs, rects);
            } else {
                in.fail("TeX text is not supported");
            }
        } else if (op == "draw_gouraud_triangles") {
            pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            const auto points = rows(in, in.field(e, "points"), 6);
            const auto colors = rows(in, in.field(e, "colors"), 12);
            const auto t = affine(in, in.field(e, "transform"));
            std::vector<std::array<std::array<double, 2>, 3>> tris;
            std::vector<std::array<std::array<double, 4>, 3>> cols;
            for (const auto& p : points) tris.push_back({{{p[0], p[1]}, {p[2], p[3]}, {p[4], p[5]}}});
            for (const auto& c : colors)
                cols.push_back({{{c[0], c[1], c[2], c[3]}, {c[4], c[5], c[6], c[7]}, {c[8], c[9], c[10], c[11]}}});
            if (tris.size() != cols.size()) in.fail("points and colors differ in length");
            if (in.error.empty()) r.drawGouraudTriangles(gc, tris, cols, t);
        } else if (op == "draw_path_collection") {
            const pdf::DrawGc gc = graphicsContext(in, in.field(e, "gc"));
            const auto c = collection(in, e);
            for (const auto& f : c.facecolors) if (f.size() != 4) in.fail("a face colour needs 4 components");
            if (in.error.empty()) r.drawPathCollection(gc, c);
        } else {
            in.fail(op + " is not supported in PDF yet");
        }
    }
    if (in.error.empty() && r.error.empty()) {
        r.finalize();
        file.finalize();
    }
    result.error = !in.error.empty() ? in.error : !r.error.empty() ? r.error : file.error;
    if (result.error.empty()) result.pdf = file.bytes();
    return result;
}

}  // namespace calculate_plot::render
