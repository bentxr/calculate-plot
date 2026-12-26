// Derived from Matplotlib 3.11.2: lib/matplotlib/category.py (UnitData, StrCategoryLocator, StrCategoryFormatter).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#include "engine/units.hpp"

#include <cmath>

namespace calculate_plot::engine {

double Categories::of(const std::string& name) {
    const auto [at, fresh] = places_.emplace(name, names.size());
    if (fresh) names.push_back(name);
    return double(at->second);
}

std::vector<double> CategoryLocator::ticks() const {
    std::vector<double> out;
    for (std::size_t i = 0; i < categories->names.size(); ++i) out.push_back(double(i));
    return out;
}

std::string CategoryFormatter::operator()(double x) const {
    const double at = std::nearbyint(x);  // round(): half to even
    return at >= 0 && at < double(categories->names.size()) ? categories->names[std::size_t(at)] : "";
}

}  // namespace calculate_plot::engine
