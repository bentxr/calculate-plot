#pragma once
// Structures written as FlatBuffers, as Arrow and Feather files write what they say of themselves. A table is the place where it
// begins, and 0 is none. What is not whole reads as nothing, and good() is then false.

#include <cstdint>
#include <cstring>
#include <string_view>

namespace calculate_plot::tables {

class FlatBuffer {
public:
    explicit FlatBuffer(std::string_view bytes) : bytes_(bytes) {}
    bool good() const { return good_; }

    std::size_t root() const { return follow(0); }
    // A number of a table, by the place of its field in the schema; `otherwise` when it is not written
    template <class T>
    T number(std::size_t table, int field, T otherwise = 0) const {
        const std::size_t at = place(table, field);
        return at ? read<T>(at) : otherwise;
    }
    std::size_t table(std::size_t parent, int field) const {
        const std::size_t at = place(parent, field);
        return at ? follow(at) : 0;
    }
    std::string_view text(std::size_t parent, int field) const {
        const Vector v = vector(parent, field, 1);
        return bytes_.substr(v.first, v.size);
    }
    struct Vector {
        std::size_t first = 0, size = 0;
    };
    Vector vector(std::size_t parent, int field, std::size_t itemSize) const {
        const std::size_t at = table(parent, field);
        if (at == 0) return {};
        const Vector v{at + 4, read<std::uint32_t>(at)};
        if (!good_ || v.size > (bytes_.size() - v.first) / itemSize) return good_ = false, Vector();
        return v;
    }
    std::size_t tableOf(const Vector& v, std::size_t item) const { return follow(v.first + 4 * item); }
    // A number at that place: of a structure in a vector
    template <class T>
    T read(std::size_t at) const {
        T v = 0;
        if (at > bytes_.size() || bytes_.size() - at < sizeof v) return good_ = false, v;
        std::uint64_t bits = 0;
        for (std::size_t i = 0; i < sizeof v; ++i) bits |= std::uint64_t(static_cast<unsigned char>(bytes_[at + i])) << (8 * i);
        return T(bits);
    }

private:
    std::size_t follow(std::size_t at) const {
        const std::uint32_t distance = read<std::uint32_t>(at);
        if (distance == 0 || distance > bytes_.size() - at) return good_ = false, 0;
        return good_ ? at + distance : 0;
    }
    std::size_t place(std::size_t table, int field) const {
        if (table == 0) return 0;
        const std::int64_t fields = std::int64_t(table) - read<std::int32_t>(table);
        if (fields < 0 || fields > std::int64_t(bytes_.size())) return good_ = false, 0;
        const std::size_t at = 4 + 2 * std::size_t(field);
        if (at + 2 > read<std::uint16_t>(std::size_t(fields))) return 0;
        const std::uint16_t distance = read<std::uint16_t>(std::size_t(fields) + at);
        return distance && good_ ? table + distance : 0;
    }

    std::string_view bytes_;
    mutable bool good_ = true;
};

}  // namespace calculate_plot::tables
