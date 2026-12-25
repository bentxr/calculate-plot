#include "support/c_locale.hpp"
#include "support/pyformat.hpp"
#include "tables/expression.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot {

const Subset* Table::subset(std::string_view subsetName) const {
    const auto s = std::find_if(subsets_.begin(), subsets_.end(), [&](const Subset& t) { return t.name == subsetName; });
    return s == subsets_.end() ? nullptr : &*s;
}

std::vector<std::string> Table::subsetNames() const {
    std::vector<std::string> names;
    for (const Subset& s : subsets_) names.push_back(s.name);
    return names;
}

bool Table::subsetNameIsFree(const std::string& subsetName, ExpressionError* error) const {
    const auto fail = [&](const std::string& message) { return *error = {message, 0, 0}, false; };
    if (tables::isReserved(subsetName)) return fail("'" + subsetName + "' means something else in an expression");
    if (!tables::isPlainName(subsetName))
        return fail("a subset's name is letters without accents, digits and _, and does not begin with a digit: '" + subsetName + "'");
    if (column(subsetName)) return fail("the table already has a column '" + subsetName + "'");
    if (subset(subsetName)) return fail("the table already has a subset '" + subsetName + "'");
    return true;
}

bool Table::addSubset(const std::string& subsetName, const std::string& expression, ExpressionError* error) {
    if (!subsetNameIsFree(subsetName, error)) return false;
    const auto type = checkExpression(expression, *this, error);
    if (!type) return false;
    if (*type != ColumnType::Boolean) return *error = {std::string("a subset needs a condition, not ") + tables::described(*type), 0, expression.size()}, false;
    Subset added;
    added.name = subsetName;
    added.expression = expression;
    const support::CLocale numbersWithPoints;
    const auto parts = tables::parseExpression(expression, *this, error);
    for (const tables::ExpressionNode& n : *parts)
        if (n.kind == tables::ExpressionNode::Kind::Subset) added.depth = std::max(added.depth, subset(n.text)->depth + 1);
    if (added.depth > 50) return *error = {"too many subsets are made of one another", 0, expression.size()}, false;
    subsets_.push_back(std::move(added));
    return true;
}

bool Table::addSubset(const std::string& subsetName, const std::vector<bool>& subsetRows, ExpressionError* error) {
    if (!subsetNameIsFree(subsetName, error)) return false;
    if (subsetRows.size() != rows())
        return *error = {"the subset has " + std::to_string(subsetRows.size()) + " rows, the table has " + std::to_string(rows()), 0, 0}, false;
    Subset added;
    added.name = subsetName;
    added.rows = subsetRows;
    subsets_.push_back(std::move(added));
    return true;
}

namespace {

// A number as an expression writes it
std::string written(double v) {
    if (std::isinf(v)) return v < 0 ? "-np.inf" : "np.inf";
    return support::pythonRepr(v);
}

// An expression as an operand: in parentheses unless it is a column
std::string operand(const std::string& e) {
    const bool quoted = e.rfind("col(\"", 0) == 0 && e.find("\")") == e.size() - 2;
    return quoted || tables::isPlainName(e) ? e : "(" + e + ")";
}

}  // namespace

std::string boxExpression(const std::string& x, double x0, double x1, const std::string& y, double y0, double y1) {
    const auto between = [](const std::string& e, double a, double b) {
        return "(" + operand(e) + " >= " + written(std::min(a, b)) + ") & (" + operand(e) + " <= " + written(std::max(a, b)) + ")";
    };
    return between(x, x0, x1) + " & " + between(y, y0, y1);
}

std::string polygonExpression(const std::string& x, const std::string& y, const std::vector<std::pair<double, double>>& points) {
    std::string out = "Path([";
    for (std::size_t i = 0; i < points.size(); ++i) out += (i == 0 ? "(" : ", (") + written(points[i].first) + ", " + written(points[i].second) + ")";
    return out + "]).contains_points(np.column_stack((" + x + ", " + y + ")))";
}

}  // namespace calculate_plot
