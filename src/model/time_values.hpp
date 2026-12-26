// Derived from Matplotlib 3.11.2: lib/matplotlib/dates.py (date2num of datetime64).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "support/json.hpp"

#include <optional>
#include <string>

namespace calculate_plot::model::units {

// A time as datetime64 and timedelta64 hold it, or a span of time: whole seconds (floored) and the rest in nanoseconds
struct Span {
    long long seconds = 0, nanoseconds = 0;
};
Span operator+(const Span& a, const Span& b);
Span operator-(const Span& a, const Span& b);
double date2num(const Span& t);  // days since 1970: seconds + ns / 1e9, over a day's seconds

// What figure files write: {"$datetime": ...}, {"$timedelta": [days, seconds, microseconds]}, and the items of
// {"$array": {"dtype": "datetime64[unit]" or "timedelta64[unit]", "data": [...]}}
const support::Json* timeArray(const support::Json& v, bool* dates, std::string* unit);  // its data; null for anything else
std::optional<Span> datetime(const support::Json& v);
std::optional<Span> timedelta(const support::Json& v);
bool isNaT(const support::Json& v);
std::optional<Span> datetime64(const support::Json& item, const std::string& unit);   // nothing for NaT
std::optional<Span> timedelta64(const support::Json& item, const std::string& unit);  // likewise
// Whether "datetime64[unit]" or "timedelta64[unit]" may be written, with these data; no error for another dtype
bool validTimeArray(const std::string& dtype, const support::Json& data, std::string* error);
bool isTimeType(const std::string& dtype);

// What an Axes' call holds once its data met the axis' units: a day number, or the place of a category
support::Json day(double number);
support::Json place(double number);
bool isDay(const support::Json& v);
bool isPlace(const support::Json& v);
const support::Json* number(const support::Json& v);  // the number of either; null for anything else

}  // namespace calculate_plot::model::units
