#pragma once
// Splits delimited text into rows of fields as Python's csv module does by default: a quote opens a quoted field only
// as its first character; inside, delimiters and line breaks are text and two quotes are one; what follows the
// closing quote is kept. \n, \r and \r\n each end a row, and an empty line is a row without fields.
// Beyond Python's: comment lines, and columns aligned with runs of spaces and tabs (the delimiter ' ').

#include <cstddef>
#include <deque>
#include <string>
#include <string_view>
#include <vector>

namespace calculate_plot::tables {

class CsvReader {
public:
    // `text` (UTF-8, its byte order mark skipped if it has one) must outlive the reader. quote '\0': no quotes.
    // Lines that begin with `comment` are skipped, when it is not empty.
    CsvReader(std::string_view text, char delimiter, char quote, std::string_view comment = {});

    // Leaves out the next `count` lines, whatever they hold.
    void skipLines(std::size_t count);

    // The next row, or false after the last. The fields stay valid until the next call.
    bool nextRow(std::vector<std::string_view>* fields);

    // The line of the text, from 1, where the last row read begins.
    std::size_t line() const { return rowLine_; }
    // The bytes of the text gone through.
    std::size_t position() const { return at_; }
    // The comment line just above the last row read, or nothing.
    std::string_view commentBefore() const { return comment_; }
    // The line where the row of a quote that is never closed begins (its field holds the rest of the text), or 0.
    std::size_t unclosedQuoteLine() const { return unclosedQuoteLine_; }

private:
    std::string_view plainField();
    std::string_view quotedField();
    bool atLineEnd() const { return text_[at_] == '\n' || text_[at_] == '\r'; }
    bool atDelimiter() const { return text_[at_] == delimiter_ || (delimiter_ == ' ' && text_[at_] == '\t'); }
    void skipSpaces();
    void skipLineEnd();

    std::string_view text_, commentPrefix_, comment_;
    char delimiter_, quote_;
    std::size_t at_ = 0;
    std::size_t line_ = 1, rowLine_ = 0, unclosedQuoteLine_ = 0;
    std::deque<std::string> unquoted_;  // the row's fields that are not a piece of the text as it stands
};

}  // namespace calculate_plot::tables
