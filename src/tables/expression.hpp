#pragma once
// Expressions over a table's columns, written as Python writes them with NumPy: "np.log10(flux) > 2 * index".

#include "calculate-plot/tables.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace calculate_plot::tables {

struct ExpressionNode {
    enum class Kind {
        Integer, Real, Boolean, Text,  // literals
        Column, Index,                 // a column by its name, the number of the row from 0
        Negate, Plus, Not,
        Add, Subtract, Multiply, Divide, FloorDivide, Modulo, Power,
        And, Or,  // of two or more
        Less, LessEqual, Greater, GreaterEqual, Equal, NotEqual,
        Function,  // np.<text>
        Subset,    // by its name
        Region,    // whether the points of two columns are inside a polygon
    } kind = Kind::Integer;
    std::int64_t integer = 0;
    double real = 0;
    bool boolean = false;
    bool ofConditions = false;   // And, Or, Not: written as a word (or by a < b < c), which takes only true and false
    std::string text;            // a literal's, or the name of a column or function
    std::vector<int> arguments;  // indices of nodes, all before this one
    std::vector<double> points;  // a region's: x, y, x, y ...
    std::size_t begin = 0, end = 0;  // its place in the text, in bytes
};

// The parts of an expression, each after those it uses; the last is the whole.
using Expression = std::vector<ExpressionNode>;

// A value of that type, for messages: "a real number"
const char* described(ColumnType type);

// Whether an expression can name a column or a subset so, without col()
bool isPlainName(std::string_view name);
// Whether a name means something else in an expression: Python's words, index, np, col
bool isReserved(std::string_view word);

// Python's grammar for numbers, texts, True and False, columns (a name, or col("any name")), index, + - * / // % **,
// comparisons, & | ~, np.pi, np.e, np.nan, np.inf and the functions of NumPy listed in expression.cpp. Unlike NumPy,
// "and", "or" and "not" work on each row, as & | ~ do, and so does a < b < c. x > 1 & y < 2, which Python reads as
// x > (1 & y) < 2, is refused.
// Path([(x, y), ...]).contains_points(np.column_stack((a, b))), as matplotlib writes it, is a region.
// Nothing, with the reason and its place in *error, when the text is not such an expression over `table`.
std::optional<Expression> parseExpression(std::string_view text, const Table& table, ExpressionError* error);

// A column's name as an expression writes it: flux, col("my flux")
std::string writtenName(std::string_view name);
// The columns and the subsets that an expression over `table` names, each once; nothing for one that is refused
std::vector<std::string> namesIn(std::string_view text, const Table& table);
// The text with a column's name replaced by another wherever it stands; as it is when it is refused
std::string withColumnRenamed(std::string_view text, const Table& table, std::string_view from, std::string_view to);
std::string withSubsetRenamed(std::string_view text, const Table& table, std::string_view from, std::string_view to);

// What a part of an expression is
struct PartValue {
    ColumnType type = ColumnType::Real;
    bool single = false;  // one value for all the rows
    bool python = false;  // a single one made of literals alone, which Python computes, not NumPy
};
// Of every part, without computing the values
std::optional<std::vector<PartValue>> checkParts(const Expression& e, const Table& table, ExpressionError* error);

}  // namespace calculate_plot::tables
