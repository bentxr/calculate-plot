#pragma once
// Structures written with Thrift's compact protocol, as Parquet files write what they say of themselves.

#include <cstdint>
#include <string_view>

namespace calculate_plot::tables {

class ThriftReader {
public:
    enum Type { Stop = 0, True = 1, False = 2, Byte = 3, I16 = 4, I32 = 5, I64 = 6, Double = 7, Binary = 8, List = 9, Set = 10, Map = 11, Struct = 12 };

    explicit ThriftReader(std::string_view bytes) : bytes_(bytes) {}
    bool good() const { return good_; }
    std::size_t at() const { return at_; }  // the bytes read

    // Calls field(id, type) for each field of a structure, which reads it with the functions below, or returns false and it is
    // passed over. The type of a condition is its value.
    template <class F>
    void structure(const F& field) {
        if (++depth_ > kDeepest) good_ = false;
        for (int id = 0; good_;) {
            const unsigned head = byte(), type = head & 15;
            if (type == Stop) break;
            id = head >> 4 ? id + int(head >> 4) : int(std::int16_t(integer()));
            if (good_ && !field(id, int(type))) skip(int(type));
        }
        --depth_;
    }
    // Calls item(type) for each item of a list, which must read it
    template <class F>
    void list(const F& item) {
        const unsigned head = byte();
        const std::uint64_t count = head >> 4 == 15 ? variable() : head >> 4;
        if (count > bytes_.size() - at_) good_ = false;  // (each has a byte at least)
        for (std::uint64_t i = 0; i < count && good_; ++i) item(int(head & 15));
    }
    std::int64_t integer() {
        const std::uint64_t v = variable();
        return std::int64_t(v >> 1) ^ -std::int64_t(v & 1);
    }
    std::string_view binary() {
        const std::uint64_t length = variable();
        if (length > bytes_.size() - at_) return good_ = false, std::string_view();
        at_ += std::size_t(length);
        return bytes_.substr(at_ - std::size_t(length), std::size_t(length));
    }
    void skip(int type) {
        switch (type) {
        case True: case False: return;
        case Byte: byte(); return;
        case I16: case I32: case I64: variable(); return;
        case Double: at_ += 8; good_ = good_ && at_ <= bytes_.size(); at_ = good_ ? at_ : bytes_.size(); return;
        case Binary: binary(); return;
        case List: case Set: return within([&] { list([&](int t) { item(t); }); });
        case Map: return within([&] {
            const std::uint64_t count = variable();
            const unsigned types = count ? byte() : 0;
            for (std::uint64_t i = 0; i < count && good_; ++i) item(int(types >> 4)), item(int(types & 15));
        });
        case Struct: return structure([](int, int) { return false; });
        default: good_ = false;
        }
    }

private:
    static constexpr int kDeepest = 32;

    unsigned byte() {
        if (at_ >= bytes_.size()) return good_ = false, 0;
        return static_cast<unsigned char>(bytes_[at_++]);
    }
    std::uint64_t variable() {
        std::uint64_t v = 0;
        for (int shift = 0; shift < 64; shift += 7) {
            const unsigned b = byte();
            v |= std::uint64_t(b & 0x7F) << shift;
            if (b < 0x80) return v;
        }
        return good_ = false, 0;
    }
    void item(int type) { type == True || type == False ? void(byte()) : skip(type); }  // (a condition has a byte in a list)
    template <class F>
    void within(const F& read) {
        if (++depth_ > kDeepest) good_ = false;
        else read();
        --depth_;
    }

    std::string_view bytes_;
    std::size_t at_ = 0;
    int depth_ = 0;
    bool good_ = true;
};

}  // namespace calculate_plot::tables
