#include "tables/column_builder.hpp"

#include "tables/file_tables.hpp"
#include "tables/text_file.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace calculate_plot::tables {

namespace {

constexpr std::int64_t kDay = std::int64_t(86400) * 1000000000;

// A whole number of any length, the highest byte first, in decimal digits
std::string digitsOf(std::string_view bytes) {
    std::string b(bytes);
    const bool negative = !b.empty() && (static_cast<unsigned char>(b[0]) & 0x80);
    if (negative) {
        for (char& c : b) c = char(~c);
        for (std::size_t i = b.size(); i-- > 0;)
            if (++b[i] != 0) break;
    }
    std::string out;
    while (b.find_first_not_of('\0') != std::string::npos) {
        unsigned rest = 0;
        for (char& c : b) rest = rest << 8 | static_cast<unsigned char>(c), c = char(rest / 10), rest %= 10;
        out += char('0' + rest);
    }
    if (out.empty()) out = "0";
    if (negative) out += '-';
    std::reverse(out.begin(), out.end());
    return out;
}

double halfOf(unsigned bits) {
    const int exponent = int(bits >> 10 & 31);
    const double part = double(bits & 1023), sign = bits >> 15 ? -1 : 1;
    if (exponent == 31) return part != 0 ? std::numeric_limits<double>::quiet_NaN() : sign * std::numeric_limits<double>::infinity();
    return sign * (exponent == 0 ? std::ldexp(part, -24) : std::ldexp(part + 1024, exponent - 25));
}

}  // namespace

ColumnType columnType(Kind kind) {
    switch (kind) {
    case Kind::Integer: case Kind::Unsigned: return ColumnType::Integer;
    case Kind::Boolean: return ColumnType::Boolean;
    case Kind::Text: case Kind::Bytes: case Kind::Uuid: return ColumnType::Text;
    case Kind::Date: case Kind::Timestamp: return ColumnType::Time;
    default: return ColumnType::Real;
    }
}

ColumnBuilder::ColumnBuilder(const ValueType& type) : column(columnType(type.kind)), type_(type) {
    if (type.kind == Kind::Duration) column.unit = "s";
}

void ColumnBuilder::count(const std::string& example) {
    if (note.count++ == 0) note.example = example;
    if (note.lines.size() < 10) note.lines.push_back(column.size() + 1);
}

void ColumnBuilder::addOutOfRange(const std::string& value) {
    note.kind = ImportNote::Kind::Unread, note.type = ColumnType::Time;
    count(value);
    column.appendMissing();
}

void ColumnBuilder::becomeReal() {
    note.kind = ImportNote::Kind::RoundedIntegers, note.type = ColumnType::Real;
    if (column.type() != ColumnType::Integer) return;
    Unconverted none;
    column = std::move(*convertColumn(column, ColumnType::Real, &none));
}

void ColumnBuilder::add(std::int64_t v) {
    std::int64_t time = 0;
    double real = 0;
    switch (type_.kind) {
    case Kind::Boolean: column.appendBoolean(v != 0); return;
    case Kind::Unsigned:
        if (v < 0) count(std::to_string(std::uint64_t(v))), becomeReal();
        [[fallthrough]];
    case Kind::Integer: column.type() == ColumnType::Integer ? column.appendInteger(v) : column.appendReal(double(std::uint64_t(v))); return;
    case Kind::Decimal:
        readReal(std::to_string(v) + "e" + std::to_string(-type_.scale), '.', &real);  // (rounded once)
        column.appendReal(real);
        return;
    case Kind::Duration: column.appendReal(double(v) / (1e9 / double(type_.unit))); return;
    case Kind::Date:
    case Kind::Timestamp:
        if (__builtin_mul_overflow(v, type_.kind == Kind::Date ? kDay : type_.unit, &time)) return addOutOfRange(std::to_string(v));
        column.appendTime(time);
        return;
    default: column.appendMissing();
    }
}

void ColumnBuilder::add(double v) { column.type() == ColumnType::Real ? void(column.appendReal(v)) : column.appendMissing(); }

void ColumnBuilder::add(std::string_view v) {
    static const char* const kHex = "0123456789abcdef";
    double real = 0;
    std::string s;
    switch (type_.kind) {
    case Kind::Text: column.appendText(textOf(v)); return;
    case Kind::Bytes:
        if (type_.width > 0) v = v.substr(0, v.find_last_not_of('\0') + 1);
        bytes_ = bytes_ || !isUtf8(v) || v.find('\0') != std::string_view::npos;
        bytes_ ? column.appendMissing() : void(column.appendText(v));
        return;
    case Kind::Decimal:
        readReal(digitsOf(v) + "e" + std::to_string(-type_.scale), '.', &real);
        column.appendReal(real);
        return;
    case Kind::Half: v.size() == 2 ? void(column.appendReal(halfOf(unsigned(static_cast<unsigned char>(v[0])) | unsigned(static_cast<unsigned char>(v[1])) << 8))) : column.appendMissing(); return;
    case Kind::Uuid:
        for (std::size_t k = 0; k < v.size(); ++k) {
            if (k == 4 || k == 6 || k == 8 || k == 10) s += '-';
            s += kHex[static_cast<unsigned char>(v[k]) >> 4], s += kHex[v[k] & 15];
        }
        column.appendText(s);
        return;
    default: column.appendMissing();
    }
}

void ColumnBuilder::addFrom(const Column& other, std::size_t row) {
    bool added = false;  // (not when the other is of another kind)
    if (!other.missing(row)) {
        switch (other.type()) {
        case ColumnType::Integer: added = column.type() == ColumnType::Real ? column.appendReal(double(other.integer(row))) : column.appendInteger(other.integer(row)); break;
        case ColumnType::Real:
            if (column.type() == ColumnType::Integer) becomeReal();  // (of whole numbers when some were too large for them)
            added = column.appendReal(other.real(row));
            break;
        case ColumnType::Boolean: added = column.appendBoolean(other.boolean(row)); break;
        case ColumnType::Text: added = column.appendText(other.text(row)); break;
        case ColumnType::Time: added = column.appendTime(other.time(row)); break;
        }
    }
    if (!added) column.appendMissing();
}

}  // namespace calculate_plot::tables
