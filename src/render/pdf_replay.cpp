#include "render/pdf_replay.hpp"

#include "render/page_replay.hpp"

#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::render {

namespace {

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
    page::replay(in, events, in.integer(in.field(*trace, "fonttype")), r);
    if (in.error.empty() && r.error.empty()) {
        r.finalize();
        file.finalize();
    }
    result.error = !in.error.empty() ? in.error : !r.error.empty() ? r.error : file.error;
    if (result.error.empty()) result.pdf = file.bytes();
    return result;
}

}  // namespace calculate_plot::render
