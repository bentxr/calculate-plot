// Derived from CPython 3.14.10: Objects/setobject.c (_shuffle_bits, frozenset_hash_impl).
// Copyright (c) 2001 Python Software Foundation; All Rights Reserved
// Licence: LICENSES/CPython.txt (PSF-2.0). Changes: licensing/changes/cpython.md
#pragma once

#include <algorithm>
#include <cstdint>
#include <vector>

namespace calculate_plot::support {

// hash(frozenset(values)) % 2**64 on a 64-bit Python, for integers below 2**61 - 1 (which hash to
// themselves); a value given more than once counts once.
inline std::uint64_t frozensetHash(std::vector<std::uint64_t> values) {
    std::sort(values.begin(), values.end());
    values.erase(std::unique(values.begin(), values.end()), values.end());
    // Xor-in shuffled bits from every entry's hash, because xor is commutative and the hash should not
    // depend on the order. (CPython includes the table's empty entries, then takes their effect out.)
    std::uint64_t hash = 0;
    for (const std::uint64_t h : values) hash ^= ((h ^ 89869747u) ^ (h << 16)) * 3644798167u;
    // Factor in the number of active entries
    hash ^= (static_cast<std::uint64_t>(values.size()) + 1) * 1927868237u;
    // Disperse patterns arising in nested frozensets
    hash ^= (hash >> 11) ^ (hash >> 25);
    hash = hash * 69069u + 907133923u;
    // -1 is reserved as an error code
    if (hash == ~std::uint64_t(0)) hash = 590923713u;
    return hash;
}

}  // namespace calculate_plot::support
