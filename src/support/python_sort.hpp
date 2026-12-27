#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numeric>
#include <vector>

namespace calculate_plot::support {

// The order that Python's sorted(keys) puts the keys in: indices into them. The same as any stable sort, except with NaN among
// the keys: no comparison with one is true, and then what comes out depends on the comparisons that list.sort makes. They are
// followed here for lists of fewer than 64 keys (a single run, found and then extended by binary insertion); in longer ones a
// NaN goes last.
inline std::vector<std::size_t> pythonSorted(const std::vector<double>& keys, bool reverse = false) {
    const std::size_t count = keys.size();
    std::vector<std::size_t> order(count);
    std::iota(order.begin(), order.end(), std::size_t(0));
    if (reverse) std::reverse(order.begin(), order.end());  // (list.sort: turned round, sorted, turned round)
    const bool none = std::none_of(keys.begin(), keys.end(), [](double k) { return std::isnan(k); });
    if (none || count >= 64) {
        std::stable_sort(order.begin(), order.end(), [&](std::size_t a, std::size_t b) {
            return std::isnan(keys[a]) || std::isnan(keys[b]) ? !std::isnan(keys[a]) && std::isnan(keys[b]) : keys[a] < keys[b];
        });
    } else if (count > 1) {
        const auto less = [&](std::size_t a, std::size_t b) { return keys[order[a]] < keys[order[b]]; };
        const auto turn = [&](std::size_t from, std::size_t to) { std::reverse(order.begin() + std::ptrdiff_t(from), order.begin() + std::ptrdiff_t(to)); };
        // count_run: how many are in order at the start, or in the contrary order, and those are turned round
        std::size_t n = 1;
        while (n < count && !less(n, n - 1)) ++n;
        if (n < count && !(n > 1 && less(0, n - 1))) {
            if (n > 1) turn(0, n);  // (all equal)
            ++n;
            std::size_t equal = 0;
            for (; n < count; ++n) {
                if (less(n, n - 1)) {
                    if (equal > 0) turn(n - equal - 1, n);
                    equal = 0;
                } else if (less(n - 1, n)) {
                    break;
                } else {
                    ++equal;
                }
            }
            if (equal > 0) turn(n - equal - 1, n);
            turn(0, n);
            while (n < count && !less(n, n - 1)) ++n;
        }
        for (; n < count; ++n) {  // binarysort
            const std::size_t pivot = order[n];
            std::size_t low = 0, high = n, middle = n / 2;
            do {
                if (keys[pivot] < keys[order[middle]]) high = middle;
                else low = middle + 1;
                middle = (low + high) / 2;
            } while (low < high);
            std::rotate(order.begin() + std::ptrdiff_t(low), order.begin() + std::ptrdiff_t(n), order.begin() + std::ptrdiff_t(n) + 1);
        }
    }
    if (reverse) std::reverse(order.begin(), order.end());
    return order;
}

}  // namespace calculate_plot::support
