#include "tables/csv.hpp"

#include <algorithm>

namespace calculate_plot::tables {

CsvReader::CsvReader(std::string_view text, char delimiter, char quote, std::string_view comment)
    : text_(text), commentPrefix_(comment), delimiter_(delimiter), quote_(quote) {
    if (text_.substr(0, 3) == "\xEF\xBB\xBF") at_ = 3;
}

// \r\n is one line end
void CsvReader::skipLineEnd() {
    at_ += text_.substr(at_, 2) == "\r\n" ? 2 : 1;
    ++line_;
}

void CsvReader::skipLines(std::size_t count) {
    for (; count > 0 && at_ < text_.size(); --count) {
        at_ = std::min(text_.find_first_of("\r\n", at_), text_.size());
        if (at_ < text_.size()) skipLineEnd();
    }
}

void CsvReader::skipSpaces() {
    while (at_ < text_.size() && atDelimiter()) ++at_;
}

// From here to the next delimiter, line end or end of the text
std::string_view CsvReader::plainField() {
    const std::size_t begin = at_;
    while (at_ < text_.size() && !atDelimiter() && !atLineEnd()) ++at_;
    return text_.substr(begin, at_ - begin);
}

std::string_view CsvReader::quotedField() {
    ++at_;
    std::string* out = nullptr;  // made when the field is not one piece of the text
    std::size_t begin = at_;
    for (;;) {
        while (at_ < text_.size() && text_[at_] != quote_) {
            if (atLineEnd())
                skipLineEnd();
            else
                ++at_;
        }
        const std::string_view piece = text_.substr(begin, at_ - begin);
        if (at_ == text_.size()) {
            unclosedQuoteLine_ = rowLine_;
            return out ? std::string_view(out->append(piece)) : piece;
        }
        ++at_;  // the quote: the first of two, or the closing one
        const bool doubled = at_ < text_.size() && text_[at_] == quote_;
        const bool ends = at_ == text_.size() || atDelimiter() || atLineEnd();
        if (ends && !doubled && !out) return piece;
        if (!out) out = &unquoted_.emplace_back();
        out->append(piece);
        if (!doubled) return out->append(plainField());
        out->push_back(quote_);
        begin = ++at_;
    }
}

bool CsvReader::nextRow(std::vector<std::string_view>* fields) {
    fields->clear();
    unquoted_.clear();
    comment_ = {};
    while (!commentPrefix_.empty() && text_.substr(at_, commentPrefix_.size()) == commentPrefix_) {
        const std::size_t end = std::min(text_.find_first_of("\r\n", at_), text_.size());
        comment_ = text_.substr(at_, end - at_);
        at_ = end;
        if (at_ < text_.size()) skipLineEnd();
    }
    const bool aligned = delimiter_ == ' ';
    if (at_ == text_.size()) return false;
    rowLine_ = line_;
    if (aligned) skipSpaces();
    if (at_ == text_.size()) return true;
    if (atLineEnd()) return skipLineEnd(), true;
    for (;;) {
        const bool quoted = quote_ != '\0' && at_ < text_.size() && text_[at_] == quote_;
        fields->push_back(quoted ? quotedField() : plainField());
        if (aligned) skipSpaces();
        if (at_ == text_.size()) return true;
        if (atLineEnd()) return skipLineEnd(), true;
        if (!aligned) ++at_;  // the delimiter
    }
}

}  // namespace calculate_plot::tables
