#pragma once
// Columns made of the values of Parquet and Arrow files, whose types are much the same.

#include "calculate-plot/tables.hpp"

#include <cstdint>
#include <string>
#include <string_view>

namespace calculate_plot::tables {

enum class Kind {
    Integer, Unsigned,
    Decimal,    // a whole number, or its bytes, with some of its digits after the point
    Date,       // days since 1970
    Duration,   // a time of the day, or a time that passes: as seconds
    Timestamp,  // since 1970
    Real, Half, Boolean, Text,
    Bytes,      // that may be a text: some programs do not say so
    Uuid,
    Unreadable  // what no column can hold
};

struct ValueType {
    Kind kind = Kind::Unreadable;
    int scale = 0;          // of a Decimal: the digits after the point
    std::int64_t unit = 1;  // of a Timestamp or a Duration, in nanoseconds
    std::size_t width = 0;  // of Bytes: when each has as many
};

ColumnType columnType(Kind kind);

class ColumnBuilder {
public:
    explicit ColumnBuilder(const ValueType& type);

    Column column;
    ImportNote note;  // of what was not read as it is; without the column's name
    bool holdsBytes() const { return bytes_; }  // that are no text: the column is not to be used

    void add(std::int64_t value);      // of the kinds that are whole numbers, and of a Boolean
    void add(double value);
    void add(std::string_view value);  // a text, or the bytes of a Decimal (the highest first), a Half (the lowest first) or a Uuid
    void addMissing() { column.appendMissing(); }
    void addOutOfRange(const std::string& value);  // a time that nanoseconds do not hold
    // A value of another column of the same kind
    void addFrom(const Column& other, std::size_t row);

private:
    void count(const std::string& example);
    void becomeReal();

    ValueType type_;
    bool bytes_ = false;
};

}  // namespace calculate_plot::tables
