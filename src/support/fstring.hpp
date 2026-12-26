#pragma once

#include "support/pyformat.hpp"
#include "support/pylambda.hpp"

#include <optional>
#include <string>
#include <vector>

namespace calculate_plot::support {

// The text of a tick: `lambda x, pos: f'<text>'`. Each field {expression:spec} holds a function of x as PyLambda reads
// them, or pos (the number of the tick), and perhaps a format specification; {{ and }} stand for the braces.
class FormatLambda {
public:
    // nothing, and why, when the text is not of that form
    static std::optional<FormatLambda> parse(const std::string& text, std::string* error);
    // The text for x (`isInt`: a NumPy integer) and pos; without pos (None) a field of it is refused
    Formatted operator()(double x, bool isInt, std::optional<int> pos) const;
    const std::string& text() const { return text_; }
    bool usesNumpy() const;

private:
    struct Piece {
        std::string literal;              // before the field
        std::optional<PyLambda> value;    // of x; unset: pos, or no field at all
        bool field = false, bare = false;  // bare: x itself
        std::string spec;
    };
    std::string text_;
    std::vector<Piece> pieces_;
};

}  // namespace calculate_plot::support
