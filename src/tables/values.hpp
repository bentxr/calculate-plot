#pragma once
// The value of a table's cell, read from its text. White space around it does not count. Each function returns
// false, and may have changed what it was given to fill, when the text is not such a value. The calling thread must be in the C locale (support/c_locale.hpp).

#include <cstdint>
#include <string>
#include <string_view>

namespace calculate_plot::tables {

// The text without the white space around it (what Python's float() skips; UTF-8)
std::string_view trimmed(std::string_view text);

// A whole number of 64 bits, as Python's int() reads it, but not 1_000 nor digits of other scripts: an identifier
// must not turn into a number unnoticed.
bool readInteger(std::string_view text, std::int64_t* value);
// A number as Python's float() reads it (nearest double; inf, infinity and nan in any case), with the same two
// exceptions and `decimalMark` for its point.
bool readReal(std::string_view text, char decimalMark, double* value);
// Whether readReal would read it, without the time it takes to find the nearest double
bool isReal(std::string_view text, char decimalMark);
// true or false, in any case
bool readBoolean(std::string_view text, bool* value);
// An ISO 8601 date, YYYY-MM or YYYY-MM-DD, then perhaps T or a space, hh[:mm[:ss[.1 to 9 digits]]] and a zone (Z or
// +hh:mm): nanoseconds since 1970 in UTC, as numpy.datetime64 reads it. A bare year is a number, not a date, and a
// date that nanoseconds cannot hold (before 1677 or after 2262, where NumPy's wrap) is none.
bool readTime(std::string_view text, std::int64_t* nanoseconds, bool* hasZone);
// The time as readTime reads it: 2026-01-02, 2026-01-02T12:30:00, 2026-01-02T12:30:00.25
std::string writtenTime(std::int64_t nanoseconds);

}  // namespace calculate_plot::tables
