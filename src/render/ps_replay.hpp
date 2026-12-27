#pragma once

#include "ps/ps_file.hpp"

#include <string>
#include <string_view>

namespace calculate_plot::render {

struct PsReplayResult {
    std::string ps;  // the file's bytes
    std::string error;
};

// Writes the PostScript (or EPS) file of a trace of the drawing calls of matplotlib's PDF renderer: its PostScript renderer is
// given the same ones. `fontDirectory` holds the fonts the trace names.
PsReplayResult replayPsTrace(std::string_view traceJson, const std::string& fontDirectory, const ps::FileOptions& options);

}  // namespace calculate_plot::render
