// Derived from Matplotlib 3.11.2: lib/matplotlib/dates.py (date2num of datetime64).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "model/time_values.hpp"

#include "axes/dates.hpp"

#include <cmath>

namespace calculate_plot::model::units {

using support::Json;

namespace {

constexpr long long kBillion = 1000000000;

Span normal(long long seconds, long long nanoseconds) {
    long long carry = nanoseconds / kBillion;
    if (nanoseconds % kBillion < 0) --carry;
    return {seconds + carry, nanoseconds - carry * kBillion};
}

const Json* only(const Json& v, const char* key) {
    return v.isObject() && v.members().size() == 1 && v.members()[0].first == key ? &v.members()[0].second : nullptr;
}

// A unit of numpy's times: its length, and how many characters of a date its texts may have
struct Unit {
    const char* name;
    Span length;
    std::size_t characters;
};
const Unit* unitNamed(const std::string& name) {
    static const Unit units[] = {{"D", {86400, 0}, 10}, {"h", {3600, 0}, 13},     {"m", {60, 0}, 16}, {"s", {1, 0}, 19},
                                 {"ms", {0, 1000000}, 23}, {"us", {0, 1000}, 26}, {"ns", {0, 1}, 29}};
    for (const Unit& u : units)
        if (name == u.name) return &u;
    return nullptr;
}

std::optional<Span> readText(std::string text, const Unit& unit) {
    if (text.size() < 10 || text.size() > unit.characters) return std::nullopt;
    if (text.size() == 13) text += ":00";
    long long nanoseconds = 0;
    if (text.size() > 19) {  // the fraction, which a datetime has to the microsecond
        if (text[19] != '.' || text.size() == 20) return std::nullopt;
        long long scale = kBillion;
        for (std::size_t i = 20; i < text.size(); ++i) {
            if (text[i] < '0' || text[i] > '9') return std::nullopt;
            nanoseconds += (text[i] - '0') * (scale /= 10);
        }
        text.resize(19);
    }
    axes::dates::DateTime d;
    if (!axes::dates::parseIso(text, &d)) return std::nullopt;
    if (std::string(unit.name) == "ns" && (d.year < 1678 || d.year > 2261)) return std::nullopt;  // (past 64 bits)
    return Span{axes::dates::toMicroseconds(d) / 1000000, nanoseconds};  // (whole seconds: the division is exact)
}

}  // namespace

Span operator+(const Span& a, const Span& b) { return normal(a.seconds + b.seconds, a.nanoseconds + b.nanoseconds); }
Span operator-(const Span& a, const Span& b) { return normal(a.seconds - b.seconds, a.nanoseconds - b.nanoseconds); }

double date2num(const Span& t) {
    double dt = double(t.seconds);
    dt += double(t.nanoseconds) / 1.0e9;
    return dt / 86400.0;
}

bool isTimeType(const std::string& dtype) { return dtype.rfind("datetime64", 0) == 0 || dtype.rfind("timedelta64", 0) == 0; }

const Json* timeArray(const Json& v, bool* dates, std::string* unit) {
    const Json* a = only(v, "$array");
    const Json* dtype = a && a->isObject() ? a->find("dtype") : nullptr;
    if (!dtype || !dtype->isString() || !isTimeType(dtype->asString())) return nullptr;
    const std::string& name = dtype->asString();
    const std::size_t open = name.find('[');
    *dates = name[0] == 'd';
    *unit = name.substr(open + 1, name.size() - open - 2);
    return a->find("data");
}

bool isNaT(const Json& v) { return v.isString() && v.asString() == "NaT"; }

std::optional<Span> datetime(const Json& v) {
    const Json* text = only(v, "$datetime");
    axes::dates::DateTime d;
    if (!text || !text->isString() || !axes::dates::parseIso(text->asString(), &d)) return std::nullopt;
    const long long us = axes::dates::toMicroseconds(d);
    return Span{0, 0} + normal(us / 1000000, us % 1000000 * 1000);
}

std::optional<Span> timedelta(const Json& v) {
    const Json* parts = only(v, "$timedelta");
    if (!parts || !parts->isArray() || parts->size() != 3) return std::nullopt;
    long long n[3];
    for (std::size_t i = 0; i < 3; ++i) {
        const Json& part = (*parts)[i];
        if (!part.isNumber() || !part.isInteger() || !(std::fabs(part.asNumber()) < 1e9)) return std::nullopt;
        n[i] = (long long)part.asNumber();
    }
    return normal(n[0] * 86400 + n[1], 0) + normal(0, n[2] * 1000);
}

std::optional<Span> datetime64(const Json& item, const std::string& unit) {
    const Unit* u = unitNamed(unit);
    return u && item.isString() && !isNaT(item) ? readText(item.asString(), *u) : std::nullopt;
}

std::optional<Span> timedelta64(const Json& item, const std::string& unit) {
    const Unit* u = unitNamed(unit);
    if (!u || !item.isNumber() || !item.isInteger() || !(std::fabs(item.asNumber()) < 1e9)) return std::nullopt;
    const long long n = (long long)item.asNumber();
    return normal(n * u->length.seconds, n * u->length.nanoseconds);
}

bool validTimeArray(const std::string& dtype, const Json& data, std::string* error) {
    if (!isTimeType(dtype)) return true;
    const bool dates = dtype[0] == 'd';
    const std::size_t open = dates ? 10 : 11;
    const std::string unit = dtype.size() > open + 2 ? dtype.substr(open + 1, dtype.size() - open - 2) : "";
    if (!unitNamed(unit) || dtype[open] != '[' || dtype.back() != ']') {
        if (error) *error = "the unit of " + dtype + " must be one of [D], [h], [m], [s], [ms], [us], [ns]";
        return false;
    }
    for (const Json& item : data.items()) {
        if (item.isArray()) {
            if (!validTimeArray(dtype, item, error)) return false;
        } else if (!isNaT(item) && !(dates ? datetime64(item, unit) : timedelta64(item, unit))) {
            if (error)
                *error = dates ? "an array of " + dtype + " holds texts YYYY-MM-DD[THH[:MM[:SS[.f]]]] no finer than its unit, or \"NaT\""
                               : "an array of " + dtype + " holds whole numbers (less than 1e9), or \"NaT\"";
            return false;
        }
    }
    return true;
}

Json day(double number) {
    return Json::object({{"$day", std::isnan(number) ? Json::object({{"$float", Json::string("nan")}}) : Json::real(number)}});
}
Json place(double number) { return Json::object({{"$place", Json::real(number)}}); }
bool isDay(const Json& v) { return only(v, "$day"); }
bool isPlace(const Json& v) { return only(v, "$place"); }
const Json* number(const Json& v) {
    const Json* n = only(v, "$day");
    return n ? n : only(v, "$place");
}

}  // namespace calculate_plot::model::units
