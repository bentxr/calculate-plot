// Derived from Matplotlib 3.11.2: lib/matplotlib/category.py (UnitData, StrCategoryLocator, StrCategoryFormatter).
// Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved
// Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

namespace calculate_plot::engine {

// UnitData: the texts an axis has met, in their order, each at the whole number of its place
struct Categories {
    std::vector<std::string> names;
    double of(const std::string& name);  // the place of a text, a new one at the end
    bool has(const std::string& name) const { return places_.count(name) > 0; }

private:
    std::map<std::string, std::size_t> places_;
};

// StrCategoryLocator and StrCategoryFormatter of an axis' categories
struct CategoryLocator {
    std::shared_ptr<const Categories> categories;
    std::vector<double> ticks() const;
};
struct CategoryFormatter {
    std::shared_ptr<const Categories> categories;
    std::string operator()(double x) const;  // the text at round(x), '' where there is none
};

}  // namespace calculate_plot::engine
