// The public drawing API (include/calculate-plot/calculate-plot.hpp) over the engine and the renderers.
#include "calculate-plot/calculate-plot.hpp"

#include "engine/engine.hpp"
#include "model/figure_model.hpp"
#include "png/png.hpp"
#include "render/replay.hpp"
#include "render/pdf_replay.hpp"
#include "render/ps_replay.hpp"
#include "render/svg_replay.hpp"
#include "support/embedded.hpp"
#include "support/c_locale.hpp"
#include "support/json.hpp"
#include "support/json_writer.hpp"
#include "tables/zip.hpp"
#include "text/text_render.h"

#include <cmath>
#include <functional>
#include <map>
#include <tuple>

namespace calculate_plot {

namespace {

std::optional<model::Figure> parsed(std::string_view figureFile, const std::vector<Table>* tables, std::string* error) {
    std::string why;
    auto figure = model::parseFigure(figureFile, &why);
    if (figure && !model::resolveTables(&*figure, tables, &why)) figure.reset();
    if (!figure && error) *error = why;
    return figure;
}

// The pixels of an Agg trace (the renderer's port draws it)
std::optional<png::Image> pixels(const engine::AggDrawing& drawing, const std::string& fontDirectory, std::string* error) {
    if (!drawing.error.empty()) return *error = drawing.error, std::nullopt;
    render::ReplayOptions replay;
    replay.fontDirectory = fontDirectory;
    auto result = render::replayTrace(drawing.trace, replay);
    if (!result.error.empty()) return *error = result.error, std::nullopt;
    return std::move(result.image);
}

// The model of a file and a canvas that can be drawn in, or why not
std::shared_ptr<const model::Figure> drawable(std::string_view figureFile, const Canvas& canvas, const std::vector<Table>* tables, std::string* error) {
    auto figure = parsed(figureFile, tables, error);
    if (!figure) return nullptr;
    if (!(canvas.devicePixelRatio > 0) || canvas.devicePixelRatio > 16) return *error = "the device pixel ratio must be above 0 and at most 16", nullptr;
    if (!(canvas.width > 0) || !(canvas.height > 0) || !std::isfinite(canvas.width) || !std::isfinite(canvas.height))
        return *error = "the canvas size must be positive and finite", nullptr;
    return std::make_shared<const model::Figure>(std::move(*figure));
}

using support::Json;

void write(support::JsonWriter& w, const Json& v) { support::writeJson(w, v); }

// The arguments a call needs at the least, as a figure file writes them
const std::map<std::string, std::string>& leastArguments() {
    static const std::map<std::string, std::string> args = {
        {"plot", "[[0, 1], [0, 1]]"},     {"scatter", "[[0, 1], [0, 1]]"},  {"fill_between", "[[0, 1], [0, 1]]"}, {"fill_betweenx", "[[0, 1], [0, 1]]"},
        {"errorbar", "[[0, 1], [0, 1]]"}, {"loglog", "[[1, 2], [1, 2]]"},   {"semilogx", "[[1, 2], [1, 2]]"},
        {"semilogy", "[[1, 2], [1, 2]]"}, {"axhspan", "[0, 1]"},  {"bar", "[[1, 2], [1, 2]]"}, {"barh", "[[1, 2], [1, 2]]"}, {"hist", "[[1, 2, 3]]"}, {"fill", "[[0, 1, 1], [0, 0, 1]]"}, {"annotate", "[\"a\", [0.5, 0.5]]"}, {"bar_label", "[{\"$ref\": \"bars\"}]"}, {"step", "[[0, 1], [0, 1]]"}, {"stairs", "[[1, 2]]"}, {"stem", "[[1, 2]]"}, {"boxplot", "[[1, 2, 3]]"}, {"violinplot", "[[1, 2, 3]]"}, {"pie", "[[1, 2, 3]]"},            {"axvspan", "[0, 1]"},
        {"hlines", "[[1], 0, 1]"},        {"vlines", "[[1], 0, 1]"},        {"set_title", "[\"a\"]"},
        {"set_xlabel", "[\"a\"]"},      {"set_ylabel", "[\"a\"]"},      {"set_xlim", "[]"},
        {"set_ylim", "[]"},           {"set_xscale", "[\"log\"]"},    {"set_yscale", "[\"log\"]"},
        {"add_axes", "[[0.1, 0.1, 0.8, 0.8]]"}, {"suptitle", "[\"a\"]"},  {"inset_axes", "[[0.5, 0.5, 0.4, 0.4]]"}, {"indicate_inset", "[[0, 0, 0.5, 0.5]]"}, {"indicate_inset_zoom", "[{\"$ref\": \"ins\"}]"}, {"secondary_xaxis", "[\"top\"]"}, {"secondary_yaxis", "[\"right\"]"},
        {"Rectangle", "[[0, 0], 1, 1]"}, {"Circle", "[[0, 0], 1]"}, {"Ellipse", "[[0, 0], 2, 1]"}, {"Arc", "[[0, 0], 2, 1]"}, {"Wedge", "[[0, 0], 1, 0, 90]"},
        {"RegularPolygon", "[[0, 0], 5]"}, {"Polygon", "[[[0, 0], [1, 0], [0, 1]]]"}, {"FancyBboxPatch", "[[0, 0], 1, 1]"}, {"FancyArrowPatch", "[[0, 0], [1, 1]]"},
        {"AnchoredText", "[\"a\", \"upper left\"]"},
        {"zoomed_inset_axes", "[{\"$ref\": \"ax\"}, 0.5]"}, {"mark_inset", "[{\"$ref\": \"ax\"}, {\"$ref\": \"ins\"}, 1, 3]"}, {"append_axes", "[\"right\", 0.5]"},
        {"AnchoredSizeBar", "[{\"$ref\": \"ax.transData\"}, 1, \"a\", \"lower left\"]"}, {"AnchoredDirectionArrows", "[{\"$ref\": \"ax.transAxes\"}, \"a\", \"b\"]"},
        {"colorbar", "[{\"$ref\": \"im\"}]"}, {"supxlabel", "[\"a\"]"}, {"supylabel", "[\"a\"]"}, {"clabel", "[{\"$ref\": \"cs\"}]"},
        {"quiverkey", "[{\"$ref\": \"q\"}, 0.5, 0.5, 1, \"a\"]"}, {"table", "[[[\"1\"]]]"}, {"set_aspect", "[\"equal\"]"}, {"set_box_aspect", "[1]"},
        {"set_facecolor", "[\"C1\"]"}, {"set_axisbelow", "[true]"}, {"set_xticks", "[[0, 1], [\"a\", \"b\"]]"}, {"set_yticks", "[[0, 1], [\"a\", \"b\"]]"},
        {"set_theta_zero_location", "[\"N\"]"}, {"set_theta_direction", "[1]"}, {"set_theta_offset", "[0]"}, {"set_thetamin", "[0]"}, {"set_thetamax", "[90]"},
        {"set_thetagrids", "[[0, 90], [\"a\", \"b\"]]"}, {"set_rgrids", "[[1, 2], [\"a\", \"b\"]]"}, {"set_rmin", "[0]"}, {"set_rmax", "[1]"}, {"set_rorigin", "[0]"}, {"set_rlabel_position", "[0]"},
        {"set_major_formatter", "[{\"$new\": \"NullFormatter\"}]"},
        {"set_minor_formatter", "[{\"$new\": \"NullFormatter\"}]"},
        // of 3D axes, where they are others or have no roles
        {"3d.voxels", R"([{"$array": {"dtype": "bool", "data": [[[true, false]]]}}])"}, {"3d.text", "[0, 0, 0, \"a\"]"}, {"3d.text2D", "[0, 0, \"a\"]"}, {"3d.set_proj_type", "[\"persp\"]"},
        {"3d.set_aspect", "[\"equal\"]"}, {"3d.set_box_aspect", "[[1, 1, 1]]"}, {"3d.set_zlabel", "[\"a\"]"}, {"3d.set_zscale", "[\"log\"]"},
        {"3d.set_zticks", "[[0, 1], [\"a\", \"b\"]]"}};
    return args;
}

// A figure file that makes the call, with `keyword` set to `value` (JSON) when there is one
std::string probe(const std::string& on, const std::string& call, const std::string& keyword, const std::string& value,
                  const std::string& args, const std::string& more = std::string()) {
    std::string kwargs = more;
    if (!keyword.empty()) kwargs += (more.empty() ? "" : ", ") + ("\"" + keyword + "\": " + value);
    kwargs = "{" + kwargs + "}";
    std::string setup, receiver, used;
    if (on.rfind("m", 0) == 0 || on == "offsetbox" || on == "patheffects" || on == "anchored_artists") {  // what a module makes
        setup = R"({"call": "subplots", "as": ["fig", "ax"]}, )";
        receiver = "\"on\": \"" + on + "\", \"as\": \"made\", ";
        // and what puts it on the axes, where the engine reads the rest of it
        used = on == "patheffects" ? R"(, {"on": "ax", "call": "plot", "args": [[1, 2]], "kwargs": {"path_effects": [{"$ref": "made"}]}})"
                                   : std::string(R"(, {"on": "ax", "call": ")") + (on == "mpatches" ? "add_patch" : "add_artist") + R"(", "args": [{"$ref": "made"}]})";
    } else if (on != "plt") {
        setup = R"({"call": "subplots", "as": ["fig", "ax"])" +
                (on == "polar" || on == "3d" ? R"(, "kwargs": {"subplot_kw": {"$dict": {"projection": ")" + on + R"("}}})" : std::string()) + "}, ";
        // what is made from a layer the figure file names
        const std::string grid = R"([[[0, 1, 2], [1, 3, 1], [0, 1, 0]]])";
        if (call == "colorbar") setup += R"({"on": "ax", "call": "imshow", "args": )" + grid + R"(, "as": "im"}, )";
        if (call == "clabel") setup += R"({"on": "ax", "call": "contour", "args": )" + grid + R"(, "as": "cs"}, )";
        if (call == "quiverkey") setup += R"({"on": "ax", "call": "quiver", "args": [[1, 2], [1, 2]], "as": "q"}, )";
        // (bar_label labels the bars of a bar call the figure file names)
        if (call == "bar_label") setup += R"({"on": "ax", "call": "bar", "args": [[1, 2], [1, 2]], "as": "bars"}, )";
        // (indicate_inset_zoom shows an inset Axes the figure file names)
        if (call == "indicate_inset_zoom") setup += R"({"on": "ax", "call": "inset_axes", "args": [[0.5, 0.5, 0.4, 0.4]], "as": "ins"}, )";
        if (call == "mark_inset") setup += R"({"on": "ax", "call": "inset_axes", "args": [[0.5, 0.5, 0.4, 0.4]], "as": "ins"}, )";
        if (on == "divider") setup += R"({"on": "axes_grid1", "call": "make_axes_locatable", "args": [{"$ref": "ax"}], "as": "divider"}, )";
        receiver = on == "inset_locator" || on == "divider" ? "\"on\": \"" + on + "\", " : on == "figure" ? R"("on": "fig", )" : on == "axes" || on == "polar" || on == "3d" ? R"("on": "ax", )" : R"("on": "ax.xaxis", )";
    }
    return R"({"version": 1, "calls": [)" + setup + "{" + receiver + R"("call": ")" + call + R"(", "args": )" + args +
           R"(, "kwargs": )" + kwargs + "}" + used + "]}";
}

// The probe's arguments with a date for every number: whether the call's data take dates. (The calls
// without numbers in their least arguments are given some.)
std::string withDates(const std::string& call, const std::string& needed) {
    static const std::map<std::string, std::string> given = {
        {"axhline", "[0]"}, {"axvline", "[0]"}, {"set_xlim", "[0, 1]"}, {"set_ylim", "[0, 1]"}, {"set_zlim", "[0, 1]"}};
    const auto it = given.find(call);
    const std::string args = it != given.end() ? it->second : needed;
    const auto parsed = support::parseJson(args, nullptr);
    if (!parsed) return {};
    bool any = false;
    std::function<void(const Json&, support::JsonWriter&)> copy = [&](const Json& v, support::JsonWriter& w) {
        if (v.isNumber()) {
            any = true;
            w.beginObject().key("$datetime").value("2020-01-01T00:00:00").endObject();
        } else if (v.isArray()) {
            w.beginArray();
            for (const Json& item : v.items()) copy(item, w);
            w.endArray();
        } else {
            write(w, v);
        }
    };
    support::JsonWriter w;
    copy(*parsed, w);
    return any ? w.text() : std::string();
}

// A value to try a property with: by its name for some, else by its kind
std::string sample(const Json& entry) {
    const std::string name = entry.find("name")->asString();
    static const std::map<std::string, std::string> byName = {
        {"shadow", "true"},           {"loc", "\"upper left\""},      {"numpoints", "2"},
        {"scatterpoints", "2"},       {"mode", "\"expand\""},          {"linespacing", "1.5"},
        {"figsize", "[4, 3]"},        {"rect", "[0, 0, 1, 1]"},          {"where", "[true, true]"},
        {"elinestyle", "\"dashed\""}, {"c", "\"C1\""},               {"labelcolor", "\"C1\""},
        {"edgecolor", "\"C1\""},    {"facecolor", "\"C1\""},         {"title", "\"a\""},
        {"hatch_linewidth", "2.0"},   {"num", "1"},                      {"width_ratios", "[1]"},
        {"height_ratios", "[1]"},     {"language", "\"en\""},          {"left", "0.25"},
        {"fontfeatures", "[\"-liga\"]"}, {"cmap", "\"magma\""},          {"norm", "\"symlog\""},
        {"NFFT", "8"},                {"pad_to", "16"},                  {"noverlap", "2"},
        {"extent", "[0, 4, 0, 4]"},   {"detrend", "{\"$func\": \"mlab.detrend_mean\"}"},
        {"vertical_axis", "\"y\""},   {"right", "0.75"},            {"bottom", "0.25"},                {"top", "0.75"},
        {"bins", "4"},                {"range", "[0, 3]"},               {"weights", "[1, 2, 1]"},
        {"cellText", "[[\"1\"]]"}, {"cellColours", "[[\"C1\"]]"}, {"rowLabels", "[\"a\"]"}, {"colLabels", "[\"a\"]"}, {"rowColours", "[\"C1\"]"},
        {"colColours", "[\"C1\"]"}, {"colWidths", "[0.5]"},       {"ticks", "[0, 1]"},                {"scilimits", "[0, 0]"},
        {"fontsize", "10"},         {"labelpad", "4"},              {"levels", "3"},               {"labels", "[\"a\", \"b\"]"},
        {"label", "\"a\""},          {"xytext", "[1, 1]"},              {"textcoords", "\"offset points\""},
        {"functions", "{\"$tuple\": [{\"$lambda\": \"x\"}, {\"$lambda\": \"x\"}]}"}};
    const Json* choices = entry.find("choices");
    if (choices && choices->size()) return "\"" + (*choices)[0].asString() + "\"";
    if (const auto it = byName.find(name); it != byName.end()) return it->second;
    const Json* kind = entry.find("kind");
    const std::string k = kind ? kind->asString() : "";
    if (k == "number") return "0.25";
    if (k == "integer") return "2";
    if (k == "bool") return "true";
    if (k == "colour") return "\"C1\"";
    if (k == "text") return "\"a\"";
    if (name == "marker") return "\"o\"";
    return {};
}

// Values for a role of a call (data/schema.json: "roles"), of a column's type: as the shape asks, of twelve rows
std::string roleValue(const std::string& shape, const std::string& type, std::size_t which, bool increasing) {
    const auto one = [&](std::size_t k) -> std::string {
        if (type == "text") return "\"C" + std::to_string(k) + "\"";  // (a colour too)
        if (type == "boolean") return k % 2 ? "true" : "false";
        if (type == "time") return R"({"$datetime": "2020-01-)" + std::to_string(k + 10) + "\"}";
        return std::to_string(k + 1);
    };
    // (not in one order, so that the points of a triangulation are on no line)
    const auto list = [&](std::size_t count, std::size_t mixed) {
        std::string out;
        for (std::size_t k = 0; k < count; ++k) out += (k ? ", " : "") + one(mixed ? k ^ mixed : k);
        return "[" + out + "]";
    };
    constexpr std::size_t kRows = 12;
    const std::string rows = list(kRows, increasing ? 0 : which % 3);
    if (shape == "one") return one(1);
    if (shape == "each") return list(1, 0);
    if (shape == "point") return list(2, 0);
    if (shape == "edges") return list(kRows + 1, 0);
    if (shape == "pairs") return "[" + list(2, 0) + ", " + list(2, 0) + "]";
    if (shape == "samples") return "[" + rows + "]";
    if (shape == "matrix" || shape == "mesh") {
        std::string out;
        for (std::size_t k = 0; k < kRows; ++k) out += (k ? ", " : "") + list(kRows, k % 4);
        return R"({"$array": {"dtype": ")" + std::string(type == "boolean" ? "bool" : "float64") + R"(", "data": [)" + out + "]}}";
    }
    return rows;
}

struct Arguments {
    std::string args, kwargs;
};

// The arguments of a call from its roles: those it needs, and `role`, when there is one, of a column's `type`. Without the
// roles that lead (X and Y of a contour) unless `role` is one of them.
Arguments roleArguments(const std::string& call, const Json& roles, const std::string& role, const std::string& type) {
    bool field = false, leading = false;
    for (const Json& r : roles.items()) {
        field = field || r.find("shape")->asString() == "matrix";
        leading = leading || (r.find("leading") && r.find("name")->asString() == role);
    }
    Arguments out;
    std::size_t which = 0;
    const auto add = [](std::string* to, const std::string& what) { *to += (to->empty() ? "" : ", ") + what; };
    for (const Json& r : roles.items()) {
        const std::string name = r.find("name")->asString();
        const bool asked = name == role;
        const std::string value = roleValue(r.find("shape")->asString(), asked ? type : "number", which++, field);
        if (r.find("required") || (r.find("leading") && leading) || (asked && !r.find("keyword"))) {
            if (r.find("position")) add(&out.args, value);
            else add(&out.kwargs, "\"" + name + "\": " + value);
        } else if (asked) {
            add(&out.kwargs, "\"" + name + "\": " + value);
        }
    }
    out.args = "[" + out.args + "]";
    if (call == "cohere") add(&out.kwargs, "\"NFFT\": 4");  // (which has to be less than the rows)
    return out;
}

}  // namespace

std::string schema(const std::string& fontDirectory) {
    const support::CLocale cLocale;
    const auto doc = support::parseJson(embedded::file("data/schema.json"), nullptr);
    if (!doc) return {};
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto outcome = [&](const std::string& figureFile) -> Json {
        std::string why;
        const auto figure = model::parseFigure(figureFile, &why);
        if (figure) why = engine::runCalls(*figure, options);
        if (why.empty()) return Json::boolean(true);
        if (why.find("unsupported keyword") != std::string::npos || why.find("not supported yet") != std::string::npos ||
            why.find("unsupported call") != std::string::npos || why.find("got an unexpected keyword argument") != std::string::npos)
            return Json::boolean(false);
        return Json();
    };
    support::JsonWriter w;
    w.beginObject().key("calls").beginArray();
    for (const Json& call : doc->find("calls")->items()) {
        const std::string on = call.find("on")->asString(), name = call.find("call")->asString();
        w.beginObject();
        const Json* roles = call.find("roles");
        const Arguments needed = roles ? roleArguments(name, *roles, "", "number") : Arguments{};
        std::string args = "[]", kwargs;
        if (const auto own = leastArguments().find(on + "." + name); own != leastArguments().end()) args = own->second;
        else if (on == "3d" && roles) std::tie(args, kwargs) = std::tie(needed.args, needed.kwargs);
        else if (name == "text") args = on == "figure" ? "[0.5, 0.5, \"a\"]" : "[0, 0, \"a\"]";
        else if (const auto it = leastArguments().find(name); it != leastArguments().end()) args = it->second;
        else if (roles) std::tie(args, kwargs) = std::tie(needed.args, needed.kwargs);
        const std::string dated = withDates(name, args);
        const Json takes = dated.empty() ? Json::boolean(false) : outcome(probe(on, name, "", "", dated, kwargs));
        w.key("dates");
        write(w, Json::boolean(takes.isBool() && takes.asBool()));
        for (const auto& [k, v] : call.members()) {
            if (k == "roles") {
                w.key(k).beginArray();
                for (const Json& role : v.items()) {
                    w.beginObject();
                    for (const auto& [ek, ev] : role.members()) {
                        w.key(ek);
                        write(w, ev);
                    }
                    w.key("takes").beginArray();
                    for (const char* type : {"number", "text", "time", "boolean"}) {
                        const Arguments given = roleArguments(name, v, role.find("name")->asString(), type);
                        const Json taken = outcome(probe(on, name, "", "", given.args, given.kwargs));
                        if (taken.isBool() && taken.asBool()) w.value(type);
                    }
                    w.endArray().endObject();
                }
                w.endArray();
                continue;
            }
            if (k != "parameters" && k != "properties") {
                w.key(k);
                write(w, v);
                continue;
            }
            w.key(k).beginArray();
            for (const Json& entry : v.items()) {
                const std::string keyword = entry.find("name")->asString();
                std::string value;
                if (k == "properties" || entry.find("kind")) value = sample(entry);
                if (!value.empty()) {
                } else if (const Json* d = entry.find("default"); d && !d->isNull() && !(d->isString() && d->asString().find('<') != std::string::npos)) {
                    support::JsonWriter one;
                    write(one, *d);
                    value = one.text();
                }
                Json supported;
                if (k == "parameters" && entry.find("required")) supported = outcome(probe(on, name, "", "", args, kwargs));
                else if (!value.empty()) supported = outcome(probe(on, name, keyword, value, args, keyword == "NFFT" ? std::string() : kwargs));
                w.beginObject();
                for (const auto& [ek, ev] : entry.members()) {
                    w.key(ek);
                    write(w, ev);
                }
                w.key("supported");
                write(w, supported);
                w.endObject();
            }
            w.endArray();
        }
        w.endObject();
    }
    w.endArray().endObject();
    return w.text();
}

void useFontBytes(std::function<std::string_view(std::string_view fileName)> bytes) { text::setFontBytes(std::move(bytes)); }

PixelSize savedSize(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    error->clear();
    const auto figure = parsed(figureFile, tables, error);
    if (!figure) return {};
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto size = engine::savedSize(*figure, options, error);
    return error->empty() ? PixelSize{size[0], size[1]} : PixelSize{};
}

std::string drawPng(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, std::string();
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto image = pixels(engine::drawAgg(*figure, options), fontDirectory, &why);
    if (!image) return *error = why, std::string();
    // (matplotlib: "cannot write empty image as PNG")
    if (image->width == 0 || image->height == 0) return *error = "the figure has no pixels: it cannot be written as a PNG", std::string();
    error->clear();
    return png::encodePng(*image, {{"Software", "calculate-plot " + std::string(versionString())}});
}

std::string drawSvg(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, std::string();
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto drawing = engine::drawSvg(*figure, options);
    if (!drawing.error.empty()) return *error = drawing.error, std::string();
    auto result = render::replaySvgTrace(drawing.trace, fontDirectory);
    if (!result.error.empty()) return *error = result.error, std::string();
    error->clear();
    return std::move(result.svg);
}

std::string drawPdf(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, std::string();
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto drawing = engine::drawPdf(*figure, options);
    if (!drawing.error.empty()) return *error = drawing.error, std::string();
    auto result = render::replayPdfTrace(drawing.trace, fontDirectory);
    if (!result.error.empty()) return *error = result.error, std::string();
    error->clear();
    return std::move(result.pdf);
}

namespace {

std::string postscript(std::string_view figureFile, bool eps, const std::string& fontDirectory, std::string* error,
                       const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, std::string();
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto drawing = engine::drawPs(*figure, options);
    if (!drawing.error.empty()) return *error = drawing.error, std::string();
    ps::FileOptions page;
    page.eps = eps, page.paper = drawing.paper, page.landscape = drawing.landscape, page.fonttype = drawing.fonttype;
    auto result = render::replayPsTrace(drawing.trace, fontDirectory, page);
    if (!result.error.empty()) return *error = result.error, std::string();
    error->clear();
    return std::move(result.ps);
}

}  // namespace

std::string drawPs(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    return postscript(figureFile, false, fontDirectory, error, tables);
}

std::string drawEps(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    return postscript(figureFile, true, fontDirectory, error, tables);
}

std::string exportPython(std::string_view figureFile, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, std::string();
    error->clear();
    return model::exportPython(*figure, versionString());
}

Script exportScript(std::string_view figureFile, const std::vector<Table>& tables, TableData data, std::string* error) {
    const support::CLocale cLocale;
    std::string why;
    if (!parsed(figureFile, &tables, &why)) return *error = why, Script{};
    auto figure = model::parseFigure(figureFile, &why);
    error->clear();
    auto code = model::codeOfTables(&*figure, tables, data);
    return {model::exportPython(*figure, versionString(), &code), std::move(code.files)};
}

std::string scriptArchive(const Script& script, const std::string& scriptName, std::string* error) {
    tables::ZipWriter archive;
    bool fits = archive.add(scriptName, script.text);
    for (const ScriptFile& file : script.files) fits = fits && archive.add(file.name, file.bytes);
    if (!fits) return *error = "the script and its tables are too large for an archive", std::string();
    error->clear();
    return archive.finish();
}

Image drawScreen(std::string_view figureFile, double devicePixelRatio, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    const auto figure = parsed(figureFile, tables, &why);
    if (!figure) return *error = why, Image{};
    if (!(devicePixelRatio > 0) || devicePixelRatio > 16) return *error = "the device pixel ratio must be above 0 and at most 16", Image{};
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    const auto image = pixels(engine::drawScreen(*figure, devicePixelRatio, options), fontDirectory, &why);
    if (!image) return *error = why, Image{};
    error->clear();
    return Image{image->width, image->height, std::vector<std::uint8_t>(image->rgba.begin(), image->rgba.end())};
}

struct DrawnFigure::Kept {
    std::string file, fonts;
    std::optional<std::vector<Table>> tables;
    engine::Drawn drawn;
    std::optional<Image> image;
};

DrawnFigure::DrawnFigure(std::unique_ptr<Kept> kept) : kept_(std::move(kept)) {}
DrawnFigure::~DrawnFigure() = default;

std::unique_ptr<DrawnFigure> DrawnFigure::open(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory,
                                               std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    auto figure = drawable(figureFile, canvas, tables, &why);
    if (!figure) return *error = why, nullptr;
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    std::unique_ptr<Kept> kept(new Kept{std::string(figureFile), fontDirectory, tables ? std::optional(*tables) : std::nullopt,
                                        {std::move(figure), canvas.devicePixelRatio, {canvas.width, canvas.height}, options}, std::nullopt});
    *error = kept->drawn.error();
    return error->empty() ? std::unique_ptr<DrawnFigure>(new DrawnFigure(std::move(kept))) : nullptr;
}

Image DrawnFigure::image(std::string* error) {
    const support::CLocale cLocale;
    error->clear();
    if (kept_->image) return *kept_->image;
    std::string why;
    const auto drawn = pixels({kept_->drawn.takeTrace(), std::string()}, kept_->fonts, &why);
    if (!drawn) return *error = why, Image{};
    return *(kept_->image = Image{drawn->width, drawn->height, std::vector<std::uint8_t>(drawn->rgba.begin(), drawn->rgba.end())});
}

std::string DrawnFigure::navigate(const Gesture& gesture, std::string* error) const {
    const support::CLocale cLocale;
    engine::NavigationGesture g;
    g.zoom = gesture.tool == Gesture::Tool::Zoom, g.free = gesture.tool == Gesture::Tool::Free;
    if (gesture.tool == Gesture::Tool::Pinch) {
        if (!(gesture.factor > 0) || !std::isfinite(gesture.factor)) return kept_->file;
        g.pinch = gesture.factor;
    }
    for (const auto& p : gesture.between) g.between.push_back({p.first, p.second});
    g.button = gesture.button;
    g.key = gesture.key;
    g.fromX = gesture.fromX, g.fromY = gesture.fromY, g.toX = gesture.toX, g.toY = gesture.toY;
    const auto result = kept_->drawn.navigate(g);
    *error = result.error;
    if (!error->empty()) return std::string();
    if (result.calls.empty()) return kept_->file;
    // the file as it was, its calls followed by the new ones
    const auto document = support::parseJson(kept_->file, nullptr);
    support::JsonWriter w;
    w.beginObject();
    for (const auto& [key, value] : document->members()) {
        w.key(key);
        if (key != "calls") {
            write(w, value);
            continue;
        }
        w.beginArray();
        for (const Json& call : value.items()) write(w, call);
        for (const model::Call& call : result.calls) {
            w.beginObject().key("on").value(call.on).key("call").value(call.method).key("args").beginArray();
            for (const Json& a : call.args) a.isNull() ? (void)w.null() : (void)w.value(a.asNumber());
            w.endArray();
            if (!call.kwargs.empty()) {
                w.key("kwargs").beginObject();
                for (const auto& [name, v] : call.kwargs) write(w.key(name), v);
                w.endObject();
            }
            w.endObject();
        }
        w.endArray();
    }
    w.endObject();
    return w.text();
}

std::vector<std::string> DrawnFigure::pointerTexts(const std::vector<std::pair<double, double>>& points, std::string* error) const {
    const support::CLocale cLocale;
    std::vector<std::array<double, 2>> at;
    for (const auto& p : points) at.push_back({p.first, p.second});
    auto result = kept_->drawn.pointerTexts(at);
    *error = result.error;
    return error->empty() ? std::move(result.texts) : std::vector<std::string>();
}

std::optional<Picked> DrawnFigure::pick(double x, double y, std::string* error) const {
    const support::CLocale cLocale;
    if (!std::isfinite(x) || !std::isfinite(y)) return *error = "the point must be finite", std::nullopt;
    const auto hit = kept_->drawn.pick({x, y});
    *error = hit.error;
    if (!hit.any) return std::nullopt;
    Picked out;
    out.call = hit.call;
    if (!kept_->tables) return out;
    if (const auto written = model::parseFigure(kept_->file, error))  // (with its references)
        for (const model::Call& call : written->calls)
            if (call.number == hit.call)
                if (auto of = model::rowOf(call, *kept_->tables, hit.index, hit.count)) out.table = std::move(of->table), out.row = of->row;
    return out;
}

std::vector<LayerRows> DrawnFigure::layerRows(std::string* error) const {
    const support::CLocale cLocale;
    error->clear();
    std::vector<LayerRows> out;
    const auto written = kept_->tables ? model::parseFigure(kept_->file, error) : std::nullopt;  // (with its references)
    if (!written) return out;
    std::map<std::size_t, model::CallRows> rows;
    std::map<std::size_t, std::size_t> counts;
    for (const model::Call& call : written->calls)
        if (auto of = model::rowsOf(call, *kept_->tables)) counts[call.number] = of->count, rows[call.number] = std::move(*of);
    if (rows.empty()) return out;
    auto items = kept_->drawn.layerItems(counts);
    *error = items.error;
    for (engine::LayerItems& layer : items.layers) {
        const model::CallRows& of = rows[layer.call];
        LayerRows made;
        made.call = layer.call;
        made.axes = std::move(layer.axes);
        made.table = of.table;
        for (const auto& [row, item] : of.items) {
            made.rows.push_back(row);
            made.x.push_back(layer.at[item][0]);
            made.y.push_back(layer.at[item][1]);
        }
        out.push_back(std::move(made));
    }
    return out;
}

std::optional<DataPoints> DrawnFigure::dataPoints(std::size_t call, const std::vector<std::pair<double, double>>& points, std::string* error) const {
    const support::CLocale cLocale;
    std::vector<std::array<double, 2>> given;
    for (const auto& p : points) given.push_back({p.first, p.second});
    const auto made = kept_->drawn.dataPoints(call, given);
    *error = made.error;
    if (!made.error.empty() || !made.found) return std::nullopt;
    DataPoints out;
    out.polar = made.polar;
    for (const auto& p : made.at) out.at.emplace_back(p[0], p[1]);
    return out;
}

// Each function by itself: the figure drawn, and asked once

std::string navigate(std::string_view figureFile, const Canvas& canvas, const Gesture& gesture, const std::string& fontDirectory,
                     std::string* error, const std::vector<Table>* tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, tables);
    return drawn ? drawn->navigate(gesture, error) : std::string();
}

std::vector<std::string> pointerTexts(std::string_view figureFile, const Canvas& canvas, const std::vector<std::pair<double, double>>& points,
                                      const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, tables);
    return drawn ? drawn->pointerTexts(points, error) : std::vector<std::string>();
}

std::optional<Picked> pick(std::string_view figureFile, const Canvas& canvas, double x, double y, const std::string& fontDirectory,
                           std::string* error, const std::vector<Table>* tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, tables);
    return drawn ? drawn->pick(x, y, error) : std::nullopt;
}

std::vector<LayerRows> layerRows(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory, std::string* error,
                                 const std::vector<Table>& tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, &tables);
    return drawn ? drawn->layerRows(error) : std::vector<LayerRows>();
}

std::optional<DataPoints> dataPoints(std::string_view figureFile, const Canvas& canvas, std::size_t call,
                                     const std::vector<std::pair<double, double>>& points, const std::string& fontDirectory, std::string* error,
                                     const std::vector<Table>* tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, tables);
    return drawn ? drawn->dataPoints(call, points, error) : std::nullopt;
}

std::vector<bool> inRegion(const std::vector<std::pair<double, double>>& corners, const std::vector<double>& x, const std::vector<double>& y) {
    return engine::pointsInRegion(corners, x, y);
}

std::vector<LayerRows> regionRows(const std::vector<LayerRows>& layers, const std::vector<std::pair<double, double>>& corners) {
    std::vector<LayerRows> out;
    for (const LayerRows& layer : layers) {
        const std::vector<bool> in = engine::pointsInRegion(corners, layer.x, layer.y);
        LayerRows some;
        some.call = layer.call;
        some.axes = layer.axes;
        some.table = layer.table;
        for (std::size_t i = 0; i < in.size(); ++i)
            if (in[i]) some.rows.push_back(layer.rows[i]), some.x.push_back(layer.x[i]), some.y.push_back(layer.y[i]);
        out.push_back(std::move(some));
    }
    return out;
}

Image drawCanvas(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const auto drawn = DrawnFigure::open(figureFile, canvas, fontDirectory, error, tables);
    return drawn ? drawn->image(error) : Image{};
}

}  // namespace calculate_plot
