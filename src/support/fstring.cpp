#include "support/fstring.hpp"

namespace calculate_plot::support {

std::optional<FormatLambda> FormatLambda::parse(const std::string& text, std::string* error) {
    FormatLambda out;
    out.text_ = text;
    Piece piece;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        if (c != '{' && c != '}') {
            piece.literal += c;
            continue;
        }
        if (i + 1 < text.size() && text[i + 1] == c) {  // {{ or }}
            piece.literal += c;
            ++i;
            continue;
        }
        const auto end = c == '{' ? text.find('}', i) : std::string::npos;
        if (end == std::string::npos) return *error = "its braces do not match", std::nullopt;
        std::string expression = text.substr(i + 1, end - i - 1);
        // (quotes, backslashes and braces inside a field mean more to Python than they do here)
        if (expression.find_first_of("'\"\\{") != std::string::npos) return *error = "a field takes no quotes, backslashes or braces", std::nullopt;
        if (const auto colon = expression.find(':'); colon != std::string::npos) {
            piece.spec = expression.substr(colon + 1);
            expression.resize(colon);
        }
        const auto first = expression.find_first_not_of(' '), last = expression.find_last_not_of(' ');
        const std::string trimmed = first == std::string::npos ? "" : expression.substr(first, last - first + 1);
        piece.field = true;
        piece.bare = trimmed == "x";
        if (trimmed != "pos") {
            piece.value = PyLambda::parse(trimmed, error);  // (it must use x: Python's own numbers could be integers)
            if (!piece.value) return std::nullopt;
        }
        out.pieces_.push_back(piece);
        piece = Piece();
        i = end;
    }
    out.pieces_.push_back(piece);
    return out;
}

bool FormatLambda::usesNumpy() const {
    for (const Piece& p : pieces_)
        if (p.value && p.value->usesNumpy()) return true;
    return false;
}

Formatted FormatLambda::operator()(double x, bool isInt, std::optional<int> pos) const {
    Formatted out;
    for (const Piece& p : pieces_) {
        out.text += p.literal;
        if (!p.field) continue;
        double value = 0;
        bool integer = false;
        if (!p.value) {
            if (!pos) return {Formatted::Unsupported, ""};
            value = *pos, integer = true;
        } else if (p.bare) {
            value = x, integer = isInt;
        } else {
            // (integer arithmetic could stay an integer, which only these specifications tell apart)
            if (isInt && (p.spec.empty() || std::string("dbcoxXn").find(p.spec.back()) != std::string::npos)) return {Formatted::Unsupported, ""};
            std::vector<double> result;
            std::string error;
            if (!p.value->apply({x}, &result, &error)) return {Formatted::Raised, error};
            value = result.at(0);
        }
        const Formatted f = braceFormat("{:" + p.spec + "}", value, integer);
        if (f.kind != Formatted::Text) return f;
        out.text += f.text;
    }
    return out;
}

}  // namespace calculate_plot::support
