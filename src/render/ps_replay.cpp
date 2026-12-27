#include "render/ps_replay.hpp"

#include "render/page_replay.hpp"

namespace calculate_plot::render {

PsReplayResult replayPsTrace(std::string_view traceJson, const std::string& fontDirectory, const ps::FileOptions& options) {
    PsReplayResult result;
    support::JsonError jsonError;
    const auto trace = support::parseJson(traceJson, &jsonError);
    if (!trace || !trace->isObject()) {
        result.error = "the trace is not valid JSON: " + jsonError.message;
        return result;
    }
    Reader in;
    if (in.integer(in.field(*trace, "version")) != 1) in.fail("unsupported trace version");
    const Json& events = in.field(*trace, "events");
    if (!events.isArray() || events.size() == 0 || in.text(in.field(events[0], "op")) != "begin")
        in.fail("a trace starts with its 'begin' event");
    if (!in.error.empty()) {
        result.error = in.error;
        return result;
    }
    const Json& begin = events[0];
    const Json* locale = trace->find("locale");
    text::FontCache fonts(fontDirectory);
    ps::RendererPs r(in.number(in.field(begin, "width")), in.number(in.field(begin, "height")),
                     in.number(in.field(begin, "image_dpi")), fonts,
                     locale && locale->isString() ? locale->asString() : text::kReferenceLocale, options.fonttype);
    if (in.error.empty()) page::replay(in, events, 3, r);
    std::string file;
    if (in.error.empty() && r.error.empty()) file = r.file(options);
    result.error = !in.error.empty() ? in.error : r.error;
    if (result.error.empty()) result.ps = std::move(file);
    return result;
}

}  // namespace calculate_plot::render
