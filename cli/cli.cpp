#include "cli.hpp"

#include "engine/engine.hpp"

#include "calculate-plot/calculate-plot.hpp"
#include "model/figure_model.hpp"
#include "png/png.hpp"
#include "render/replay.hpp"
#include "render/pdf_replay.hpp"
#include "render/ps_replay.hpp"
#include "render/svg_replay.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <optional>
#include <sstream>

namespace calculate_plot::cli {

namespace {

const char* const kUsage =
    "usage: cplot --version | --licenses | --help\n"
    "       cplot replay TRACE.json OUT.png --fonts DIR\n"
    "       cplot replay-svg SVG-TRACE.json OUT.svg --fonts DIR\n"
    "       cplot replay-pdf PDF-TRACE.json OUT.pdf --fonts DIR\n"
    "       cplot export-py FIGURE.json OUT.py [--table NAME=FILE]... [--inline]\n"
    "       cplot draw FIGURE.json OUT.png|OUT.svg|OUT.pdf|OUT.eps|OUT.ps|OUT.json --fonts DIR [--table NAME=FILE]...\n";

const char* const kHelp =
    "cplot: draws figures from calculate-plot figure files.\n"
    "\n"
    "  --version    print the version\n"
    "  --licenses   print the third-party notices and licence texts of this program\n"
    "  --help       print this help\n"
    "  replay       draw a trace recorded from matplotlib's Agg renderer as a PNG\n"
    "  replay-svg   write a trace recorded from matplotlib's SVG renderer as SVG\n"
    "  replay-pdf   write a trace recorded from matplotlib's PDF renderer as PDF\n"
    "  --fonts DIR  where the fonts named in a trace are\n"
    "  export-py    write a figure file as a Python script that draws it with Matplotlib\n"
    "  draw         draw a figure file as Matplotlib's savefig would: a PNG, an SVG, a PDF, or (.json) the\n"
    "               draw calls of the PNG\n"
    "  --table NAME=FILE\n"
    "               a table that the figure refers to by that name: a CSV file, or another text file of columns\n"
    "               (export-py writes the tables as CSV files beside the script)\n"
    "  --inline     write the tables in the script itself\n";

std::optional<std::string> readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream text;
    text << in.rdbuf();
    return text.str();
}

bool writeFile(const std::string& path, const std::string& bytes) {
    std::ofstream out(path, std::ios::binary);
    out << bytes;
    return bool(out);
}

// What reading a table's file changed or left out, a line for each
void tell(const std::string& path, const std::vector<ImportNote>& notes, std::ostream& err) {
    for (const ImportNote& n : notes) {
        const std::string column = "column '" + n.column + "'";
        err << "cplot: " << path << ": ";
        switch (n.kind) {
        case ImportNote::Kind::MixedColumn:
            err << column << " is text because of values that are not "
                << (n.type == ColumnType::Time ? "times" : n.type == ColumnType::Boolean ? "true or false" : "numbers");
            break;
        case ImportNote::Kind::RoundedIntegers: err << column << " loses digits of whole numbers that need more than 64 bits"; break;
        case ImportNote::Kind::ShortRows: err << "rows with fewer fields than columns"; break;
        case ImportNote::Kind::LongRows: err << "rows with more fields than names"; break;
        case ImportNote::Kind::UnclosedQuote: err << "a quote that is not closed"; break;
        case ImportNote::Kind::Unread: err << column << " has values that are not of its type, left out"; break;
        case ImportNote::Kind::LeftOut: err << column << " is left out: no column can hold its type, " << n.example << "\n"; continue;
        }
        err << ": " << n.count << (n.lines.size() > 1 ? " (lines " : " (line ");
        for (std::size_t i = 0; i < n.lines.size(); ++i) err << (i ? ", " : "") << n.lines[i];
        err << (n.lines.size() < n.count ? ", ...)\n" : ")\n");
    }
}

// Takes every --table NAME=FILE out of the arguments and reads its file; 0, or the status to end with
int takeTables(std::vector<std::string>* args, std::vector<Table>* tables, std::ostream& err) {
    for (std::size_t i = 1; i < args->size();) {
        if ((*args)[i] != "--table") {
            ++i;
            continue;
        }
        const std::string given = i + 1 < args->size() ? (*args)[i + 1] : "";
        const std::size_t equals = given.find('=');
        if (equals == given.npos || equals == 0 || equals + 1 == given.size()) {
            err << kUsage;
            return 2;
        }
        args->erase(args->begin() + std::ptrdiff_t(i), args->begin() + std::ptrdiff_t(i) + 2);
        const std::string path = given.substr(equals + 1);
        const auto bytes = readFile(path);
        if (!bytes) {
            err << "cplot: cannot read " << path << "\n";
            return 1;
        }
        std::vector<ImportNote> notes;
        if (holdsTables(*bytes)) {
            std::string error;
            const auto all = tablesIn(*bytes, {}, &error);
            auto table = all ? readTableIn(*bytes, 0, {}, &notes, &error) : std::nullopt;
            if (!table) {
                err << "cplot: " << path << ": " << error << "\n";
                return 1;
            }
            if (all->size() > 1) err << "cplot: " << path << ": it has " << all->size() << " tables; the first is read, '" << (*all)[0].name << "'\n";
            tables->push_back(std::move(*table));
        } else {
            tables->push_back(readText(*bytes, inspectText(*bytes).format, &notes));
        }
        tables->back().name = given.substr(0, equals);
        tell(path, notes, err);
    }
    return 0;
}

// replay / replay-svg / replay-pdf: TRACE OUT --fonts DIR
int replay(const std::vector<std::string>& args, std::ostream& err) {
    if (args.size() != 5 || args[3] != "--fonts") {
        err << kUsage;
        return 2;
    }
    const auto trace = readFile(args[1]);
    if (!trace) {
        err << "cplot: cannot read " << args[1] << "\n";
        return 1;
    }
    std::string output, error;
    if (args[0] == "replay") {
        render::ReplayOptions options;
        options.text = render::TextMode::Text;
        options.fontDirectory = args[4];
        const auto result = render::replayTrace(*trace, options);
        error = result.error;
        output = png::encodePng(result.image, {{"Software", "calculate-plot " + std::string(versionString())}});
    } else if (args[0] == "replay-pdf") {
        const auto result = render::replayPdfTrace(*trace, args[4]);
        error = result.error;
        output = result.pdf;
    } else {
        const auto result = render::replaySvgTrace(*trace, args[4]);
        error = result.error;
        output = result.svg;
    }
    if (!error.empty()) {
        err << "cplot: " << args[1] << ": " << error << "\n";
        return 1;
    }
    if (!writeFile(args[2], output)) {
        err << "cplot: cannot write " << args[2] << "\n";
        return 1;
    }
    return 0;
}

bool endsWith(const std::string& s, const std::string& ending) {
    return s.size() >= ending.size() && s.compare(s.size() - ending.size(), ending.size(), ending) == 0;
}

// export-py: FIGURE OUT [--table NAME=FILE]... [--inline]
int exportPy(std::vector<std::string> args, std::ostream& err) {
    std::vector<Table> tables;
    if (const int status = takeTables(&args, &tables, err)) return status;
    const auto option = std::find(args.begin(), args.end(), "--inline");
    const TableData data = option == args.end() ? TableData::Beside : TableData::Inline;
    if (option != args.end()) args.erase(option);
    if (args.size() != 3) {
        err << kUsage;
        return 2;
    }
    const auto text = readFile(args[1]);
    if (!text) {
        err << "cplot: cannot read " << args[1] << "\n";
        return 1;
    }
    std::string error;
    const Script script = exportScript(*text, tables, data, &error);
    if (!error.empty()) {
        err << "cplot: " << args[1] << ": " << error << "\n";
        return 1;
    }
    const std::filesystem::path directory = std::filesystem::path(args[2]).parent_path();
    // a file that is there with other contents may be the data themselves: it is not written over
    for (const ScriptFile& f : script.files) {
        const std::string path = (directory / f.name).string();
        const auto there = readFile(path);
        if (there && *there != f.bytes) {
            err << "cplot: " << path << " is there already, with other contents: write the script in another directory, or with --inline\n";
            return 1;
        }
    }
    std::vector<std::pair<std::string, const std::string*>> outputs;
    for (const ScriptFile& f : script.files) outputs.emplace_back((directory / f.name).string(), &f.bytes);
    outputs.emplace_back(args[2], &script.text);
    for (const auto& [path, bytes] : outputs)
        if (!writeFile(path, *bytes)) {
            err << "cplot: cannot write " << path << "\n";
            return 1;
        }
    return 0;
}

// draw: FIGURE OUT --fonts DIR [--table NAME=FILE]...
int draw(std::vector<std::string> args, std::ostream& err) {
    std::vector<Table> tables;
    if (const int status = takeTables(&args, &tables, err)) return status;
    if (args.size() != 5 || args[3] != "--fonts") {
        err << kUsage;
        return 2;
    }
    const std::string& out = args[2];
    const bool png = endsWith(out, ".png"), svg = endsWith(out, ".svg"), pdf = endsWith(out, ".pdf"),
               eps = endsWith(out, ".eps"), ps = endsWith(out, ".ps"), calls = endsWith(out, ".json");
    if (!png && !svg && !pdf && !eps && !ps && !calls) {
        err << "cplot: " << out << ": the output must end in .png, .svg, .pdf, .eps, .ps or .json\n";
        return 2;
    }
    const auto text = readFile(args[1]);
    if (!text) {
        err << "cplot: cannot read " << args[1] << "\n";
        return 1;
    }
    std::string output, error;
    auto figure = model::parseFigure(*text, &error);
    if (figure && model::resolveTables(&*figure, &tables, &error)) {
        engine::DrawOptions options;
        options.fontDirectory = args[4];
        if (svg) {
            const auto drawing = engine::drawSvg(*figure, options);
            error = drawing.error;
            if (error.empty()) {
                const auto result = render::replaySvgTrace(drawing.trace, args[4]);
                error = result.error;
                output = result.svg;
            }
        } else if (pdf) {
            const auto drawing = engine::drawPdf(*figure, options);
            error = drawing.error;
            if (error.empty()) {
                const auto result = render::replayPdfTrace(drawing.trace, args[4]);
                error = result.error;
                output = result.pdf;
            }
        } else if (eps || ps) {
            const auto drawing = engine::drawPs(*figure, options);
            error = drawing.error;
            if (error.empty()) {
                ps::FileOptions page;
                page.eps = eps, page.paper = drawing.paper, page.landscape = drawing.landscape, page.fonttype = drawing.fonttype;
                const auto result = render::replayPsTrace(drawing.trace, args[4], page);
                error = result.error;
                output = result.ps;
            }
        } else {
            const auto drawing = engine::drawAgg(*figure, options);
            error = drawing.error;
            output = drawing.trace;
            if (error.empty() && png) {
                render::ReplayOptions replay;
                replay.fontDirectory = args[4];
                const auto result = render::replayTrace(drawing.trace, replay);
                error = result.error;
                // (matplotlib: "cannot write empty image as PNG")
                if (error.empty() && (result.image.width == 0 || result.image.height == 0))
                    error = "the figure has no pixels: it cannot be written as a PNG";
                output = png::encodePng(result.image, {{"Software", "calculate-plot " + std::string(versionString())}});
            }
        }
    }
    if (!error.empty()) {
        err << "cplot: " << args[1] << ": " << error << "\n";
        return 1;
    }
    if (!writeFile(out, output)) {
        err << "cplot: cannot write " << out << "\n";
        return 1;
    }
    return 0;
}

}  // namespace

int run(const std::vector<std::string>& args, std::ostream& out, std::ostream& err) {
    if (args.empty()) {
        err << kUsage;
        return 2;
    }
    const std::string& option = args[0];
    if (option == "--version") {
        out << "cplot " << versionString() << "\n";
        return 0;
    }
    if (option == "--licenses") {
        for (const auto& item : licenceTexts()) out << "==> " << item.path << " <==\n" << item.text << "\n";
        return 0;
    }
    if (option == "replay" || option == "replay-svg" || option == "replay-pdf") return replay(args, err);
    if (option == "draw") return draw(args, err);
    if (option == "export-py") return exportPy(args, err);
    if (option == "--help") {
        out << kHelp;
        return 0;
    }
    err << "cplot: unknown option " << option << "\n" << kUsage;
    return 2;
}

}  // namespace calculate_plot::cli
