// Derived from Matplotlib 3.11.2: lib/matplotlib/backends/_backend_pdf_ps.py (GlyphMap, CharacterTracker).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "text/text_render.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::pdf {

// CharacterTracker with subsets of 256 characters (Type 3 fonts): which characters and glyphs of each
// font are used, and the code each has in its subset.
class CharacterTracker {
public:
    struct Code {
        int subset;
        unsigned charcode;  // 0 to 255
    };
    // One subset: its codes in the order they were given (a dict's), each with its glyph.
    using Subset = std::vector<std::pair<unsigned, unsigned>>;

    // track_glyph: the characters (one or more) that `glyph` of the font `file` stands for
    Code trackGlyph(const std::string& file, const std::u32string& chars, unsigned glyph);
    const Subset& used(const std::string& file, int subset) const;
    // subset_to_unicode: the characters behind a code
    const std::u32string& toUnicode(const std::string& file, int subset, unsigned charcode) const;

private:
    struct Font {
        std::map<std::pair<std::u32string, unsigned>, Code> forward;
        std::map<std::pair<int, unsigned>, std::u32string> inverse;
        std::vector<Subset> subsets{1};
    };
    std::map<std::string, Font> fonts_;
};

}  // namespace calculate_plot::pdf
