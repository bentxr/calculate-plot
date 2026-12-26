// Derived from Matplotlib 3.11.2: lib/matplotlib/dates.py (date2num, num2date, DateLocator, RRuleLocator,
// AutoDateLocator, YearLocator, MicrosecondLocator, DateFormatter, AutoDateFormatter) and lib/matplotlib/ticker.py
// (MultipleLocator, _Edge_integer, as they use them).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "axes/dateutil.hpp"

#include <array>
#include <string>
#include <utility>
#include <vector>

namespace calculate_plot::axes::dates {


// datetime.fromisoformat of 'YYYY-MM-DD[THH:MM[:SS[.ffffff]]]' (no time zone); false when it is not one
bool parseIso(const std::string& text, DateTime* out);
std::string isoFormat(const DateTime& d);  // datetime.isoformat()

// date2num: days since the epoch 1970-01-01T00:00:00 (through datetime64[us], as NumPy computes it)
double date2num(const DateTime& d);
// num2date: the datetime of a day number (np.round of the microseconds; within 20 microseconds far from the
// epoch); false and matplotlib's message outside years 1 to 9999
bool num2date(double x, DateTime* out, std::string* error);

// datetime.strftime in the C locale, of a date in UTC, with glibc's extensions (%-d, %e, %k, %F ...); false for a directive
// it does not have
bool strftime(const DateTime& d, const std::string& fmt, std::string* out);


// AutoDateLocator(minticks=5, maxticks=None, interval_multiples): the ticks of a view (days), from the locator
// get_locator picks for its span (YearLocator, an RRuleLocator or a MicrosecondLocator); the frequency it picked
// stays for the formatter (AutoDateFormatter reads _get_unit()).
struct AutoDateLocator {
    bool intervalMultiples = true;
    int minticks = 5;
    std::array<int, 7> maxticks{11, 12, 11, 12, 11, 11, 8};  // of each frequency, years to microseconds
    Freq freq = YEARLY;  // self._freq: the last one picked
    // __call__ for the view (vmin, vmax); false and why where matplotlib raises
    bool ticks(double vmin, double vmax, std::vector<double>* out, std::string* error);
    std::pair<double, double> nonsingular(double vmin, double vmax) const;
    double unit() const;  // _get_unit()
};

// The unit of a frequency in days (RRuleLocator.get_unit_generic, and AutoDateLocator's of microseconds)
double unitOf(Freq freq);

// The locators with a rule of their own: YearLocator, MonthLocator ... SecondLocator, MicrosecondLocator; and AutoDateLocator
struct DateLocator {
    enum Kind { Auto, Year, Rules, Microsecond };
    Kind kind = Auto;
    AutoDateLocator chooser;
    Rule rule;  // of Year (its interval, month and day) and Rules
    double interval = 1;  // of Microsecond
    bool ticks(double vmin, double vmax, std::vector<double>* out, std::string* error);
    std::pair<double, double> nonsingular(double vmin, double vmax) const;
    double unit() const;
};

// ConciseDateFormatter: the labels of all the ticks, as short as they can be, and what they leave out as the offset
struct ConciseDateFormatter {
    std::array<std::string, 6> formats{"%Y", "%b", "%d", "%H:%M", "%H:%M", "%S.%f"};
    std::array<std::string, 6> zeroFormats{"", "%Y", "%b", "%b-%d", "%H:%M", "%H:%M"};
    std::array<std::string, 6> offsetFormats{"", "%Y", "%Y-%b", "%Y-%b-%d", "%Y-%b-%d", "%Y-%b-%d %H:%M"};
    bool showOffset = true;
    std::string offset;  // written by the last formatTicks
    bool formatTicks(const std::vector<double>& values, bool inverted, std::vector<std::string>* out, std::string* error);
};

// AutoDateFormatter(locator) with the rcParams' formats (date.autoformatter.*): the format of the first scale
// that is at least the locator's unit
struct AutoDateFormatter {
    // year, month, day, hour, minute, second, microsecond
    std::array<std::string, 7> formats{"%Y", "%Y-%m", "%Y-%m-%d", "%m-%d %H", "%d %H:%M", "%H:%M:%S", "%M:%S.%f"};
    std::string defaultFormat = "%Y-%m-%d";
    bool format(double x, double unit, std::string* out, std::string* error) const;
};

}  // namespace calculate_plot::axes::dates
