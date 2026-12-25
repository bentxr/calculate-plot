// Derived from NumPy 2.5.3: numpy/_core/src/npymath/npy_math_internal.h.src (npy_floor_divide, npy_remainder, npy_divmod),
// numpy/_core/src/umath/loops.c.src and loops_arithmetic.dispatch.c.src (floor_divide, remainder and power of int64)
// numpy/_core/src/multiarray/number.c (fast_scalar_power) and calculation.c (PyArray_Round), and
// numpy/_core/src/umath/clip.cpp.
// Copyright (c) 2005-2025, NumPy Developers. All rights reserved.
// Licence: LICENSES/NumPy.txt (BSD-3-Clause). Changes: licensing/changes/numpy.md
#pragma once
// NumPy's elementwise arithmetic where C++'s own operators do something else.

#include <cmath>
#include <cstdint>
#include <limits>
#include <type_traits>

namespace calculate_plot::tables {

// + - * of int64, which wrap
inline std::int64_t wrappedSum(std::int64_t a, std::int64_t b) { return std::int64_t(std::uint64_t(a) + std::uint64_t(b)); }
inline std::int64_t wrappedDifference(std::int64_t a, std::int64_t b) { return std::int64_t(std::uint64_t(a) - std::uint64_t(b)); }
inline std::int64_t wrappedProduct(std::int64_t a, std::int64_t b) { return std::int64_t(std::uint64_t(a) * std::uint64_t(b)); }

// a // b and a % b of int64: rounded down; 0 when b is 0
inline std::int64_t floorDivide(std::int64_t a, std::int64_t b) {
    if (b == 0) return 0;
    if (b == -1) return wrappedDifference(0, a);
    const std::int64_t q = a / b;
    return ((a > 0) != (b > 0) && q * b != a) ? q - 1 : q;
}
inline std::int64_t floorRemainder(std::int64_t a, std::int64_t b) {
    if (b == 0 || b == -1) return 0;
    const std::int64_t r = a % b;
    return r != 0 && (a > 0) != (b > 0) ? r + b : r;
}

// a ** b of int64, b >= 0, wrapping
inline std::int64_t wrappedPower(std::int64_t a, std::int64_t b) {
    std::int64_t out = 1;
    for (; b > 0; b >>= 1) {
        if (b & 1) out = wrappedProduct(out, a);
        a = wrappedProduct(a, a);
    }
    return out;
}

// a % b of float64: with the sign of b
inline double floorRemainder(double a, double b) {
    const double mod = std::fmod(a, b);
    if (b == 0) return mod;  // (NaN)
    if (mod == 0) return std::copysign(0.0, b);
    return (b < 0) != (mod < 0) ? mod + b : mod;
}

// a // b of float64
inline double floorDivide(double a, double b) {
    if (b == 0) return a / b;
    const double mod = std::fmod(a, b);
    double quotient = (a - mod) / b;
    if (mod != 0 && (b < 0) != (mod < 0)) quotient -= 1.0;
    if (quotient == 0) return std::copysign(0.0, a / b);
    const double floored = std::floor(quotient);
    return quotient - floored > 0.5 ? floored + 1.0 : floored;
}

// An array of float64 to the power of one number: 2, -1 and 0.5 are the square, the reciprocal and the square root
inline double powerOfArray(double x, double exponent) {
    if (exponent == 2.0) return x * x;
    if (exponent == -1.0) return 1.0 / x;
    if (exponent == 0.5) return std::sqrt(x);
    return std::pow(x, exponent);
}

// np.minimum and np.maximum: NaN if either is; the second of two equal ones, which tells 0.0 from -0.0
template <typename T> T minimumOf(T a, T b) {
    if constexpr (std::is_floating_point_v<T>)
        if (std::isnan(a)) return a;
    return a < b ? a : b;
}
template <typename T> T maximumOf(T a, T b) {
    if constexpr (std::is_floating_point_v<T>)
        if (std::isnan(a)) return a;
    return a > b ? a : b;
}

// np.sign
template <typename T> T signOf(T a) {
    if (a > 0) return T(1);
    if (a < 0) return T(-1);
    return a == 0 ? T(0) : a;  // (NaN stays)
}

// 10.0 ** decimals for np.round, ten by ten: not the nearest double beyond 10 ** 22
inline double powerOfTen(std::int64_t decimals) {
    double power = 1.0;
    for (; decimals > 0 && std::isfinite(power); --decimals) power *= 10.0;
    return power;
}

// np.round(a, decimals), with power = 10 ** |decimals|: halves to even, after multiplying (2.675 to 2 decimals is 2.68)
inline double rounded(double a, bool wholeDigits, double power) {  // (to `power`, or to 1 / power)
    return wholeDigits ? std::rint(a / power) * power : std::rint(a * power) / power;
}
// The same of a whole number, computed as a float64; what does not fit is the smallest int64, as x86 converts it
inline std::int64_t rounded(std::int64_t a, bool wholeDigits, double power) {
    if (!wholeDigits) return a;
    const double r = rounded(double(a), true, power);
    return r >= -0x1p63 && r < 0x1p63 ? std::int64_t(r) : std::numeric_limits<std::int64_t>::min();
}

}  // namespace calculate_plot::tables
