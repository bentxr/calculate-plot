#include "tables/values.hpp"

#include <charconv>
#include <cstdlib>
#include <limits>
#include <string>

namespace calculate_plot::tables {

namespace {

bool isDigit(char c) { return c >= '0' && c <= '9'; }

// `text` in lower case is `word`
bool isWord(std::string_view text, std::string_view word) {
    if (text.size() != word.size()) return false;
    for (std::size_t i = 0; i < text.size(); ++i)
        if ((text[i] >= 'A' && text[i] <= 'Z' ? text[i] - 'A' + 'a' : text[i]) != word[i]) return false;
    return true;
}

// The bytes of the white space character `text` begins with, or 0
std::size_t spaceAtStart(std::string_view text) {
    if (text.empty()) return 0;
    const unsigned char c = static_cast<unsigned char>(text[0]);
    if (c == ' ' || (c >= '\t' && c <= '\r')) return 1;
    if (c < 0x80) return 0;
    for (const std::string_view space : {"\xC2\x85", "\xC2\xA0", "\xE1\x9A\x80", "\xE2\x80\xA8", "\xE2\x80\xA9", "\xE2\x80\xAF", "\xE2\x81\x9F", "\xE3\x80\x80"})
        if (text.substr(0, space.size()) == space) return space.size();
    // U+2000 ... U+200A
    return text.size() >= 3 && text.substr(0, 2) == "\xE2\x80" && static_cast<unsigned char>(text[2]) >= 0x80 && static_cast<unsigned char>(text[2]) <= 0x8A ? 3 : 0;
}

std::size_t spaceAtEnd(std::string_view text) {
    for (std::size_t n = 1; n <= 3 && n <= text.size(); ++n)
        if (spaceAtStart(text.substr(text.size() - n)) == n) return n;
    return 0;
}

// Days from 1970-01-01 to a date of the Gregorian calendar
std::int64_t daysFromEpoch(int year, int month, int day) {
    const int y = month <= 2 ? year - 1 : year;  // (years that begin in March: the leap day is their last)
    const int dayOfYear = (153 * (month > 2 ? month - 3 : month + 9) + 2) / 5 + day - 1;
    return 365LL * y + y / 4 - y / 100 + y / 400 + dayOfYear - 719468;
}

// The year, month and day of a number of days since 1970
void dateOf(std::int64_t days, int* year, int* month, int* day) {
    const std::int64_t shifted = days + 719468;  // since March 1 of the year 0
    const std::int64_t era = (shifted >= 0 ? shifted : shifted - 146096) / 146097, ofEra = shifted - era * 146097;  // (400 years)
    const std::int64_t yearOfEra = (ofEra - ofEra / 1460 + ofEra / 36524 - ofEra / 146096) / 365;
    const int dayOfYear = int(ofEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100)), fromMarch = (5 * dayOfYear + 2) / 153;
    *day = dayOfYear - (153 * fromMarch + 2) / 5 + 1;
    *month = fromMarch < 10 ? fromMarch + 3 : fromMarch - 9;
    *year = int(yearOfEra + era * 400) + (*month <= 2 ? 1 : 0);
}

// `count` digits at the start of *text, taken from it
bool takeDigits(std::string_view* text, std::size_t count, int* value) {
    if (text->size() < count) return false;
    *value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        if (!isDigit((*text)[i])) return false;
        *value = *value * 10 + ((*text)[i] - '0');
    }
    text->remove_prefix(count);
    return true;
}

bool take(std::string_view* text, char c) {
    if (text->empty() || (*text)[0] != c) return false;
    text->remove_prefix(1);
    return true;
}

}  // namespace

std::string_view trimmed(std::string_view text) {
    const auto plain = [](char c) { return c > ' ' && c <= '~'; };
    if (!text.empty() && plain(text.front()) && plain(text.back())) return text;
    while (const std::size_t n = spaceAtStart(text)) text.remove_prefix(n);
    while (const std::size_t n = spaceAtEnd(text)) text.remove_suffix(n);
    return text;
}

bool readInteger(std::string_view text, std::int64_t* value) {
    text = trimmed(text);
    if (text.size() > 1 && text[0] == '+' && isDigit(text[1])) text.remove_prefix(1);  // (from_chars takes only a minus)
    const auto read = std::from_chars(text.data(), text.data() + text.size(), *value);
    return read.ec == std::errc() && read.ptr == text.data() + text.size() && !text.empty();
}

namespace {

// A number's text, taken apart
struct RealParts {
    enum { No, Infinity, NaN, Digits } kind = No;
    bool negative = false;
    std::string_view unsignedText;
    std::size_t mark = std::string_view::npos;  // where the decimal mark is in it
    std::uint64_t digits = 0;  // its digits as a whole number, to be multiplied by 10**power,
    std::int64_t power = 0;
    bool tooMany = false;      // unless there are more of them than fit
};

RealParts realParts(std::string_view text, char decimalMark) {
    RealParts out;
    text = trimmed(text);
    out.negative = !text.empty() && text[0] == '-';
    if (out.negative || (!text.empty() && text[0] == '+')) text.remove_prefix(1);
    out.unsignedText = text;
    if (!text.empty() && !isDigit(text[0]) && text[0] != decimalMark) {
        if (isWord(text, "inf") || isWord(text, "infinity")) out.kind = RealParts::Infinity;
        if (isWord(text, "nan")) out.kind = RealParts::NaN;
        return out;
    }
    // digits, with a decimal mark anywhere, then perhaps an exponent
    std::size_t at = 0;
    for (; at < text.size(); ++at) {
        if (isDigit(text[at])) {
            out.tooMany = out.tooMany || out.digits >= 1'000'000'000'000'000'000;  // (18 zeros: one digit more still fits)
            if (!out.tooMany) out.digits = out.digits * 10 + std::uint64_t(text[at] - '0');
        } else if (text[at] == decimalMark && out.mark == std::string_view::npos) {
            out.mark = at;
        } else {
            break;
        }
    }
    const bool marked = out.mark != std::string_view::npos;
    if (at == std::size_t(marked)) return out;  // no digit
    const std::int64_t decimals = marked ? std::int64_t(at - out.mark - 1) : 0;
    bool negative = false;
    std::int64_t exponent = 0;
    if (at < text.size()) {
        if (text[at] != 'e' && text[at] != 'E') return out;
        ++at;
        if (at < text.size() && (text[at] == '+' || text[at] == '-')) negative = text[at++] == '-';
        if (at == text.size()) return out;
        for (; at < text.size(); ++at) {
            if (!isDigit(text[at])) return out;
            if (exponent < 1'000'000'000'000) exponent = exponent * 10 + (text[at] - '0');  // (more says no more)
        }
    }
    out.kind = RealParts::Digits;
    out.power = (negative ? -exponent : exponent) - decimals;
    return out;
}

}  // namespace

bool isReal(std::string_view text, char decimalMark) { return realParts(text, decimalMark).kind != RealParts::No; }

bool readReal(std::string_view text, char decimalMark, double* value) {
    static constexpr double kPowers[] = {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
                                         1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22};
    const RealParts parts = realParts(text, decimalMark);
    switch (parts.kind) {
    case RealParts::No: return false;
    case RealParts::Infinity: *value = std::numeric_limits<double>::infinity(); break;
    case RealParts::NaN: *value = std::numeric_limits<double>::quiet_NaN(); break;
    case RealParts::Digits:
        if (!parts.tooMany && parts.digits <= std::uint64_t(1) << 53 && parts.power >= -22 && parts.power <= 22) {
            // both are doubles exactly, so that one operation gives the nearest double
            const double digits = double(parts.digits);
            *value = parts.power < 0 ? digits / kPowers[-parts.power] : digits * kPowers[parts.power];
        } else {
            std::string pointed(parts.unsignedText);  // (strtod wants a point, and an end)
            if (parts.mark != std::string_view::npos) pointed[parts.mark] = '.';
            *value = std::strtod(pointed.c_str(), nullptr);  // (infinite when too large, 0 when too small, as in Python)
        }
    }
    if (parts.negative) *value = -*value;
    return true;
}

bool readBoolean(std::string_view text, bool* value) {
    text = trimmed(text);
    *value = isWord(text, "true");
    return *value || isWord(text, "false");
}

bool readTime(std::string_view text, std::int64_t* nanoseconds, bool* hasZone) {
    text = trimmed(text);
    *hasZone = false;
    int year = 0, month = 0, day = 1, hour = 0, minute = 0, second = 0, fraction = 0, offset = 0;
    if (!takeDigits(&text, 4, &year) || !take(&text, '-') || !takeDigits(&text, 2, &month) || month < 1 || month > 12) return false;
    if (!text.empty()) {
        if (!take(&text, '-') || !takeDigits(&text, 2, &day)) return false;
        const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
        const int days = month == 2 ? (leap ? 29 : 28) : month == 4 || month == 6 || month == 9 || month == 11 ? 30 : 31;
        if (day < 1 || day > days) return false;
    }
    if (!text.empty()) {
        if (!take(&text, 'T') && !take(&text, ' ')) return false;
        if (!takeDigits(&text, 2, &hour) || hour > 23) return false;
        if (take(&text, ':')) {
            if (!takeDigits(&text, 2, &minute) || minute > 59) return false;
            if (take(&text, ':')) {
                if (!takeDigits(&text, 2, &second) || second > 59) return false;
                if (take(&text, '.')) {
                    std::size_t places = 0;
                    while (places < text.size() && isDigit(text[places])) ++places;
                    if (places == 0 || places > 9 || !takeDigits(&text, places, &fraction)) return false;
                    for (; places < 9; ++places) fraction *= 10;
                }
            }
        }
        if (take(&text, 'Z')) {
            *hasZone = true;
        } else if (!text.empty()) {
            const int sign = text[0] == '-' ? -1 : 1;
            int hours = 0, minutes = 0;
            if (!take(&text, '+') && !take(&text, '-')) return false;
            if (!takeDigits(&text, 2, &hours) || !take(&text, ':') || !takeDigits(&text, 2, &minutes) || hours > 23 || minutes > 59) return false;
            offset = sign * (hours * 60 + minutes);
            *hasZone = true;
        }
        if (!text.empty()) return false;
    }
    std::int64_t seconds = daysFromEpoch(year, month, day) * 86400 + hour * 3600 + (minute - offset) * 60 + second, rest = fraction;
    if (seconds < 0 && rest > 0) ++seconds, rest -= 1'000'000'000;  // both of one sign, so that neither step below overflows
    constexpr std::int64_t kMost = std::numeric_limits<std::int64_t>::max(), kSecond = 1'000'000'000;
    if (seconds > kMost / kSecond || seconds < -(kMost / kSecond)) return false;
    seconds *= kSecond;
    if (rest > 0 ? seconds > kMost - rest : seconds < -kMost - rest) return false;
    *nanoseconds = seconds + rest;
    return true;
}

std::string writtenTime(std::int64_t nanoseconds) {
    constexpr std::int64_t kSecond = 1'000'000'000, kDay = 86400 * kSecond;
    std::int64_t days = nanoseconds / kDay, rest = nanoseconds % kDay;
    if (rest < 0) rest += kDay, --days;
    int year = 0, month = 0, day = 0;
    dateOf(days, &year, &month, &day);
    const auto digits = [](std::int64_t v, std::size_t count) {
        const std::string s = std::to_string(v);
        return std::string(count > s.size() ? count - s.size() : 0, '0') + s;
    };
    std::string out = digits(year, 4) + "-" + digits(month, 2) + "-" + digits(day, 2);
    if (rest == 0) return out;
    const std::int64_t second = rest / kSecond;
    out += "T" + digits(second / 3600, 2) + ":" + digits(second / 60 % 60, 2) + ":" + digits(second % 60, 2);
    if (rest % kSecond == 0) return out;
    out += "." + digits(rest % kSecond, 9);
    return out.substr(0, out.find_last_not_of('0') + 1);
}

}  // namespace calculate_plot::tables
