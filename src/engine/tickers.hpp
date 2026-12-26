// Derived from Matplotlib 3.11.2: lib/matplotlib/ticker.py (Locator, Formatter and their classes).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include "axes/dates.hpp"
#include "axes/log_ticker.hpp"
#include "axes/more_tickers.hpp"
#include "axes/ticker.hpp"
#include "engine/units.hpp"
#include "rc/rc_params.hpp"
#include "support/fstring.hpp"

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace calculate_plot::engine {

class Axis;

// A Locator the figure file made, or one asked of an axis (get_major_locator). It reads the limits and the data of the
// last axis that took it (Locator.set_axis), whichever axis asks.
struct TickLocator {
    struct Null {};
    struct Fixed {
        std::vector<double> locs;
        std::optional<int> nbins;
        bool integer = false;  // an array of integers, which a formatter may write otherwise than floats
    };
    struct AutoMinor {
        std::optional<int> ndivs;
        bool ndivsRead = false;  // the first use reads the rcParam where ndivs was None
    };
    std::variant<Null, Fixed, axes::IndexLocator, axes::LinearLocator, axes::MultipleLocator, axes::MaxNLocator, axes::LogLocator,
                 axes::SymmetricalLogLocator, axes::AsinhLocator, axes::LogitLocator, AutoMinor, CategoryLocator, axes::dates::DateLocator>
        kind;
    std::weak_ptr<Axis*> axis;
    bool isDefault = false;  // an axis' own (isDefault_majloc), given by get_major_locator
    double dateUnit() const;  // what AutoDateFormatter reads: _get_unit(), or 1 for one that is not of dates

    std::vector<double> ticks(Axis& asking);                                        // __call__
    // tick_values(vmin, vmax) of a locator in no axis; false for those that need one (or that are not ported so)
    bool tickValues(double vmin, double vmax, const rc::Params& rc, std::vector<double>* out) const;
    std::pair<double, double> nonsingular(double v0, double v1, Axis& asking);
    std::pair<double, double> viewLimits(double v0, double v1, Axis& asking);

private:
    Axis& axisOr(Axis& asking) const;
};

// A Formatter, likewise
struct TickFormatter {
    struct Fixed {
        std::vector<std::string> labels;
        std::string offset;
    };
    struct Function {
        support::FormatLambda label;
        std::string offset;
    };
    struct FormatStr {
        std::string format;
    };
    struct StrMethod {
        std::string format;
    };
    // DateFormatter (a format alone), AutoDateFormatter (the format for the locator's unit) and ConciseDateFormatter (its
    // offset is of the first or the last tick, as the locator's axis goes)
    struct Dates {
        std::variant<std::string, axes::dates::AutoDateFormatter, axes::dates::ConciseDateFormatter> how;
        std::shared_ptr<TickLocator> locator;
    };
    std::variant<Fixed, Function, FormatStr, StrMethod, axes::ScalarFormatter, axes::EngFormatter, axes::PercentFormatter,
                 axes::LogFormatterSciNotation, axes::LogitFormatter, CategoryFormatter, Dates>
        kind;
    std::weak_ptr<Axis*> axis;
    bool isDefault = false;

    // format_ticks(values); `integers`: they are integers
    std::vector<std::string> labels(const std::vector<double>& locs, bool integers, Axis& asking);
    std::string offsetText() const;  // get_offset
    axes::ScalarFormatter* scalar();  // a ScalarFormatter, an EngFormatter being one
    // format_data_short(value) of the formatters that write it as a tick without a position; nothing for the others
    std::optional<std::string> labelOf(double value, Axis& asking) const;
    void setLocator(const std::shared_ptr<TickLocator>& locator);  // _set_locator: the locator of its axis is another

private:
    Axis& axisOr(Axis& asking) const;
    support::Formatted text(double x, bool isInt, std::optional<int> pos, Axis& of) const;
};

}  // namespace calculate_plot::engine
