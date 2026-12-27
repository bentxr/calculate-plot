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

// CharacterTracker: which characters and glyphs of each
// font are used, and the code each has in its subset.
class CharacterTracker {
public:
    // `subsetSize`: how many characters a font of the file may have (_FONT_MAX_GLYPH): 256 as Type 3, 65536 as Type 42
    explicit CharacterTracker(std::size_t subsetSize = 256) : subsetSize_(subsetSize) {}
    struct Code {
        int subset;
        unsigned charcode;  // less than the subset's size
    };
    // One subset: its codes in the order they were given (a dict's), each with its glyph.
    using Subset = std::vector<std::pair<unsigned, unsigned>>;

    // track_glyph: the characters (one or more) that `glyph` of the font `file` stands for
    Code trackGlyph(const std::string& file, const std::u32string& chars, unsigned glyph);
    const Subset& used(const std::string& file, int subset) const;
    const std::vector<std::string>& files() const { return files_; }  // the fonts used, in the order they came
    int subsets(const std::string& file) const { return int(fonts_.at(file).subsets.size()); }
    // subset_to_unicode: the characters behind a code
    const std::u32string& toUnicode(const std::string& file, int subset, unsigned charcode) const;

private:
    struct Font {
        std::map<std::pair<std::u32string, unsigned>, Code> forward;
        std::map<std::pair<int, unsigned>, std::u32string> inverse;
        std::vector<Subset> subsets{1};
    };
    std::size_t subsetSize_;
    std::map<std::string, Font> fonts_;
    std::vector<std::string> files_;
};

}  // namespace calculate_plot::pdf
