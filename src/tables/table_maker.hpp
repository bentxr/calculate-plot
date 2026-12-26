#pragma once
// The derived columns of a table: the order they are computed in, and their values when something they use changes.

#include "calculate-plot/tables.hpp"

#include <string>
#include <vector>

namespace calculate_plot {

class TableMaker {
public:
    explicit TableMaker(Table* table) : t_(*table) {}

    // Makes a column that is there a derived one, without computing it: its values are those of the expression already.
    // False, with the reason, when the expression is refused or makes another type.
    bool setMade(const std::string& columnName, const std::string& expression, std::string* error);
    // False, with the reason, when a derived column is made of itself or of too many others
    bool checkOrder(std::string* error);
    // Computes again what is made of `changed`, and checks the subsets that are.
    bool compute(const std::string& changed, std::string* error);

    // Those of `before`, computed for this table
    bool makeAll(const Table& before, std::string* error);

    static constexpr int kDeepest = 50;  // columns made of columns, or of subsets, that are made of others

private:
    struct Made {
        std::string name, expression;
        bool isSubset = false;
        std::vector<std::string> uses;  // of those that are made of others too
    };
    // The derived columns, and the subsets that have a condition, each after those it uses
    bool order(std::vector<Made>* sorted, std::string* error) const;
    void set(const std::string& columnName, Column column);  // its values
    Table& t_;
};

}  // namespace calculate_plot
