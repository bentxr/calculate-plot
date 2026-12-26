#pragma once
// What finding out a text file's format (inspectText) and reading it have in common.

#include "calculate-plot/tables.hpp"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace calculate_plot::tables {

// The start of a value, to show: at most 200 bytes, whole characters
std::string exampleOf(std::string_view text);

// By the byte order mark, else UTF-8 if the bytes are, else Windows-1252
TextFormat::Encoding encodingOf(std::string_view bytes);
// The bytes as UTF-8 without a byte order mark: a piece of `bytes`, or *storage filled. A lone surrogate and an odd last byte of
// UTF-16 become U+FFFD; the five bytes Windows-1252 does not define are read as Latin-1's.
std::string_view decoded(std::string_view bytes, TextFormat::Encoding encoding, std::string* storage);

// What the values of a column could be, by its texts one after another
class ColumnScan {
public:
    explicit ColumnScan(char decimalMark) : decimalMark_(decimalMark) {}
    void add(std::string_view text, std::size_t line);  // not a missing one
    // Integer, Real, Boolean or Time when every text is one; Text otherwise, and when none was given
    ColumnType type() const;
    bool empty() const { return count_ == 0; }
    // What the column's type hides, if anything: MixedColumn or RoundedIntegers (without the column's name)
    std::optional<ImportNote> note() const;

private:
    struct Misfits {
        std::size_t count = 0;
        std::vector<std::size_t> lines;  // the first ten
        std::string example;             // the first one
        void add(std::string_view text, std::size_t line);
    };
    char decimalMark_;
    std::size_t count_ = 0;
    Misfits notIntegers_, notReals_, notBooleans_, notTimes_;
    Misfits tooLong_;  // whole numbers that 64 bits do not hold
    std::optional<bool> zone_;  // whether the first time has a zone: those that differ in it do not go with it
};

// Whether a text can stand in a column of that type (an integer's column takes reals: it would become one)
bool fits(std::string_view text, ColumnType type, char decimalMark);
// Whether the bytes are UTF-8 (without surrogates)
bool isUtf8(std::string_view s);
bool isMissing(std::string_view text, const TextFormat& format);

// Names for `count` columns: those given, trimmed, "column N" for those that lack one, and "_2", "_3" ... after a repeated one
std::vector<std::string> columnNames(const std::vector<std::string_view>& given, std::size_t count);
// The names in a comment line above the data
std::vector<std::string_view> namesInComment(std::string_view comment, const TextFormat& format);

}  // namespace calculate_plot::tables
