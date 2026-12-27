// A TrueType font file with only some of a font's glyphs, their numbers kept: what a Type 42 font embeds.
#pragma once

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstddef>
#include <string>
#include <vector>

namespace calculate_plot::text {

struct TrueTypeSubset {
    std::string data;                      // the font file; empty when the font has no TrueType outlines
    std::vector<std::size_t> breakpoints;  // where its tables and glyphs begin, in order, and its end
};

// The font of `face` with the glyphs `glyphs`, those they are made of, and glyph 0. The others up to the last one are empty.
TrueTypeSubset trueTypeSubset(FT_Face face, const std::vector<unsigned>& glyphs);

}  // namespace calculate_plot::text
