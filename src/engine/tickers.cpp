// Derived from Matplotlib 3.11.2: lib/matplotlib/ticker.py (Locator, Formatter and their classes).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md

#include "engine/tickers.hpp"

#include "engine/axes.hpp"
#include "support/raised.hpp"

#include <type_traits>

namespace calculate_plot::engine {

namespace {

std::string fixMinus(const std::string& s, bool unicode) {
    if (!unicode) return s;
    std::string out;
    for (char c : s) out += c == '-' ? std::string("\xe2\x88\x92") : std::string(1, c);
    return out;
}

Axis& lastTaker(const std::weak_ptr<Axis*>& axis, Axis& asking) {
    const auto kept = axis.lock();
    return kept ? **kept : asking;
}

bool roundNumbers(const Axis& of) { return of.rc().text("axes.autolimit_mode") == "round_numbers"; }

}  // namespace

Axis& TickLocator::axisOr(Axis& asking) const { return lastTaker(axis, asking); }
Axis& TickFormatter::axisOr(Axis& asking) const { return lastTaker(axis, asking); }

std::vector<double> TickLocator::ticks(Axis& asking) {
    Axis& of = axisOr(asking);
    const auto view = of.viewInterval();
    const auto visitor = [&](auto& l) -> std::vector<double> {
        using L = std::decay_t<decltype(l)>;
        if constexpr (std::is_same_v<L, Null>) {
            return {};
        } else if constexpr (std::is_same_v<L, Fixed>) {
            return Axis::fixedLocatorValues(l.locs, l.nbins);
        } else if constexpr (std::is_same_v<L, CategoryLocator>) {
            return l.ticks();
        } else if constexpr (std::is_same_v<L, axes::dates::DateLocator>) {
            std::vector<double> out;
            std::string error;
            if (!l.ticks(view[0], view[1], &out, &error)) support::noteRaised(error);
            return out;
        } else if constexpr (std::is_same_v<L, axes::IndexLocator>) {
            const auto data = of.dataInterval();
            if (!std::isfinite(data[0]) || !std::isfinite(data[1])) {  // (np.arange from infinity to minus infinity)
                support::noteRaised("Maximum allowed size exceeded");
                return {};
            }
            return l.tickValues(data[0], data[1]);
        } else if constexpr (std::is_same_v<L, axes::AsinhLocator>) {
            return l(view[0], view[1]);
        } else if constexpr (std::is_same_v<L, AutoMinor>) {
            if (of.scale() == "log") return {};  // (it does not work on logarithmic scales: a warning)
            if (!l.ndivsRead && !l.ndivs) l.ndivs = of.minorDivisions();
            l.ndivsRead = true;
            axes::AutoMinorLocator minor;
            minor.ndivs = l.ndivs;
            return minor(of.majorTickLocs(), view[0], view[1]);
        } else {
            if constexpr (std::is_same_v<L, axes::MaxNLocator> || std::is_same_v<L, axes::LogLocator> || std::is_same_v<L, axes::LogitLocator>)
                l.tickSpace = of.tickSpace();
            if constexpr (std::is_same_v<L, axes::LogLocator> || std::is_same_v<L, axes::LogitLocator>) l.minpos = of.minpos();
            if constexpr (std::is_same_v<L, axes::MaxNLocator>) l.roundNumbers = roundNumbers(of);
            return l.tickValues(view[0], view[1]);
        }
    };
    return std::visit(visitor, kind);
}

bool TickLocator::tickValues(double vmin, double vmax, const rc::Params& rc, std::vector<double>* out) const {
    if (!axis.expired()) return false;
    const auto visitor = [&](auto l) {  // (a copy: what it reads of an axis is not kept)
        using L = std::decay_t<decltype(l)>;
        if constexpr (std::is_same_v<L, Null>) {
            out->clear();
        } else if constexpr (std::is_same_v<L, Fixed>) {
            *out = Axis::fixedLocatorValues(l.locs, l.nbins);
        } else if constexpr (std::is_same_v<L, AutoMinor> || std::is_same_v<L, CategoryLocator> || std::is_same_v<L, axes::dates::DateLocator> ||
                             std::is_same_v<L, axes::LogitLocator>) {
            return false;
        } else {
            if constexpr (std::is_same_v<L, axes::LogLocator>) l.classic = rc.boolean("_internal.classic_mode");
            if constexpr (std::is_same_v<L, axes::MaxNLocator>) l.roundNumbers = rc.text("axes.autolimit_mode") == "round_numbers";
            *out = l.tickValues(vmin, vmax);
        }
        return true;
    };
    return std::visit(visitor, kind);
}

std::pair<double, double> TickLocator::nonsingular(double v0, double v1, Axis& asking) {
    Axis& of = axisOr(asking);
    if (auto* log = std::get_if<axes::LogLocator>(&kind)) {
        log->minpos = of.sharedMinpos();
        return log->nonsingular(v0, v1);
    }
    if (auto* logit = std::get_if<axes::LogitLocator>(&kind)) {
        logit->minpos = of.minpos();
        return logit->nonsingular(v0, v1);
    }
    if (const auto* date = std::get_if<axes::dates::DateLocator>(&kind)) return date->nonsingular(v0, v1);
    return axes::nonsingular(v0, v1, 0.05);
}

std::pair<double, double> TickLocator::viewLimits(double v0, double v1, Axis& asking) {
    Axis& of = axisOr(asking);
    const bool round = roundNumbers(of);
    const auto visitor = [&](auto& l) -> std::pair<double, double> {
        using L = std::decay_t<decltype(l)>;
        if constexpr (std::is_same_v<L, axes::MaxNLocator>) {
            l.tickSpace = of.tickSpace();
            l.roundNumbers = round;
            return l.viewLimits(v0, v1);
        } else if constexpr (std::is_same_v<L, Null> || std::is_same_v<L, Fixed> || std::is_same_v<L, AutoMinor> ||
                             std::is_same_v<L, CategoryLocator> || std::is_same_v<L, axes::dates::DateLocator> || std::is_same_v<L, axes::IndexLocator> || std::is_same_v<L, axes::AsinhLocator>) {
            return axes::nonsingular(v0, v1);
        } else {
            if constexpr (std::is_same_v<L, axes::LogLocator>) l.minpos = of.sharedMinpos();
            if constexpr (std::is_same_v<L, axes::LogitLocator>) l.tickSpace = of.tickSpace();
            return l.viewLimits(v0, v1, round);
        }
    };
    return std::visit(visitor, kind);
}

double TickLocator::dateUnit() const {
    const auto* date = std::get_if<axes::dates::DateLocator>(&kind);
    return date ? date->unit() : 1.0;
}

void TickFormatter::setLocator(const std::shared_ptr<TickLocator>& locator) {
    if (auto* dates = std::get_if<Dates>(&kind); dates && std::holds_alternative<axes::dates::AutoDateFormatter>(dates->how)) dates->locator = locator;
}

axes::ScalarFormatter* TickFormatter::scalar() {
    if (auto* s = std::get_if<axes::ScalarFormatter>(&kind)) return s;
    return std::get_if<axes::EngFormatter>(&kind);
}

support::Formatted TickFormatter::text(double x, bool isInt, std::optional<int> pos, Axis& of) const {
    const bool unicode = of.rc().boolean("axes.unicode_minus");
    const auto visitor = [&](const auto& f) -> support::Formatted {
        using F = std::decay_t<decltype(f)>;
        if constexpr (std::is_same_v<F, Fixed>) {
            return {support::Formatted::Text, pos && std::size_t(*pos) < f.labels.size() ? f.labels[std::size_t(*pos)] : ""};
        } else if constexpr (std::is_same_v<F, Function>) {
            return f.label(x, isInt, pos);
        } else if constexpr (std::is_same_v<F, FormatStr>) {
            return axes::formatStrFormatter(f.format, x, isInt);
        } else if constexpr (std::is_same_v<F, StrMethod>) {
            if (!pos) return {support::Formatted::Unsupported, ""};
            return axes::strMethodFormatter(f.format, x, *pos, unicode, isInt);
        } else if constexpr (std::is_same_v<F, Dates>) {
            std::string out, error;
            bool ok = false;
            if (const auto* own = std::get_if<axes::dates::AutoDateFormatter>(&f.how)) {
                ok = own->format(x, f.locator ? f.locator->dateUnit() : 1.0, &out, &error);
            } else {  // (a ConciseDateFormatter called for one value: its defaultfmt, '%Y'; and format_data_short its whole date)
                const auto* format = std::get_if<std::string>(&f.how);
                axes::dates::DateTime d;
                ok = axes::dates::num2date(x, &d, &error);
                if (ok && !axes::dates::strftime(d, format ? *format : pos ? "%Y" : "%Y-%m-%d %H:%M:%S", &out)) return {support::Formatted::Unsupported, ""};
            }
            return {ok ? support::Formatted::Text : support::Formatted::Raised, ok ? out : error};
        } else if constexpr (std::is_same_v<F, axes::PercentFormatter>) {
            const auto view = of.viewInterval();
            return {support::Formatted::Text, fixMinus(f(x, view[0], view[1]), unicode)};
        } else {
            return {support::Formatted::Text, f(x)};
        }
    };
    return std::visit(visitor, kind);
}

std::vector<std::string> TickFormatter::labels(const std::vector<double>& locs, bool integers, Axis& asking) {
    Axis& of = axisOr(asking);
    // set_locs
    const auto view = of.viewInterval();
    const bool unicode = of.rc().boolean("axes.unicode_minus");
    if (auto* s = scalar()) {
        auto settings = s->settings();
        settings.unicodeMinus = unicode;
        s->setSettings(settings);
        s->setViewInterval(view[0], view[1]);
    }
    if (auto* s = std::get_if<axes::ScalarFormatter>(&kind)) s->setLocs(locs);
    if (auto* eng = std::get_if<axes::EngFormatter>(&kind)) eng->setLocs(locs);
    if (auto* logit = std::get_if<axes::LogitFormatter>(&kind)) logit->setLocs(locs);
    if (auto* log = std::get_if<axes::LogFormatterSciNotation>(&kind)) {
        const auto own = log->linthresh;  // None: the linthresh of the axis' transform, where it has one
        if (!own && of.scale() == "symlog") log->linthresh = of.scaleOptions().linthresh;
        log->unicodeMinus = unicode;
        log->setLocs(view[0], view[1]);
        log->linthresh = own;
    }
    std::vector<std::string> out;
    if (auto* dates = std::get_if<Dates>(&kind)) {
        if (auto* concise = std::get_if<axes::dates::ConciseDateFormatter>(&dates->how)) {
            const auto taker = dates->locator ? dates->locator->axis.lock() : nullptr;
            std::string error;
            if (!concise->formatTicks(locs, taker && (*taker)->viewInterval()[1] < (*taker)->viewInterval()[0], &out, &error)) support::noteRaised(error), out.assign(locs.size(), "");
            return out;
        }
    }
    for (std::size_t i = 0; i < locs.size(); ++i) {
        const support::Formatted f = text(locs[i], integers, int(i), of);
        if (f.kind != support::Formatted::Text)
            support::noteRaised(f.kind == support::Formatted::Raised ? f.text : "this tick format is not supported yet");
        out.push_back(f.kind == support::Formatted::Text ? f.text : "");
    }
    return out;
}

std::string TickFormatter::offsetText() const {
    const auto visitor = [](const auto& f) -> std::string {
        using F = std::decay_t<decltype(f)>;
        if constexpr (std::is_same_v<F, Fixed> || std::is_same_v<F, Function>) return f.offset;
        else if constexpr (std::is_same_v<F, axes::ScalarFormatter> || std::is_same_v<F, axes::EngFormatter>) return f.offsetText();
        else if constexpr (std::is_same_v<F, Dates>) return std::holds_alternative<axes::dates::ConciseDateFormatter>(f.how) ? std::get<axes::dates::ConciseDateFormatter>(f.how).offset : "";
        else return "";
    };
    return std::visit(visitor, kind);
}

std::optional<std::string> TickFormatter::labelOf(double value, Axis& asking) const {
    const support::Formatted f = text(value, false, std::nullopt, axisOr(asking));
    if (f.kind != support::Formatted::Text) return std::nullopt;
    return f.text;
}

}  // namespace calculate_plot::engine
