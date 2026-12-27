#include "support/c_locale.hpp"
#include "support/pyformat.hpp"
#include "tables/expression.hpp"
#include "tables/table_maker.hpp"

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

namespace {

// A condition's depth among the subsets of the table, or nothing with the reason
std::optional<int> conditionDepth(const std::string& expression, const Table& table, ExpressionError* error) {
    const auto type = checkExpression(expression, table, error);
    if (!type) return std::nullopt;
    if (*type != ColumnType::Boolean) {
        *error = {std::string("a subset needs a condition, not ") + tables::described(*type), 0, expression.size()};
        return std::nullopt;
    }
    int depth = 0;
    const support::CLocale numbersWithPoints;
    const auto parts = tables::parseExpression(expression, table, error);
    for (const tables::ExpressionNode& n : *parts)
        if (n.kind == tables::ExpressionNode::Kind::Subset) depth = std::max(depth, table.subset(n.text)->depth + 1);
    return depth;
}

constexpr int kDeepest = 50;

bool tooDeep(const std::string& expression, ExpressionError* error) {
    *error = {"too many subsets are made of one another", 0, expression.size()};
    return false;
}

}  // namespace

bool Table::addSubset(const std::string& subsetName, const std::string& expression, ExpressionError* error) {
    if (!subsetNameIsFree(subsetName, error)) return false;
    const auto depth = conditionDepth(expression, *this, error);
    if (!depth) return false;
    if (*depth > kDeepest) return tooDeep(expression, error);
    Subset added;
    added.name = subsetName;
    added.expression = expression;
    added.depth = *depth;
    subsets_.push_back(std::move(added));
    return true;
}

bool Table::addSubset(const std::string& subsetName, const std::vector<bool>& subsetRows, ExpressionError* error) {
    if (!subsetNameIsFree(subsetName, error)) return false;
    if (!rowsAreAsMany(subsetRows, error)) return false;
    Subset added;
    added.name = subsetName;
    added.rows = subsetRows;
    subsets_.push_back(std::move(added));
    return true;
}

bool Table::rowsAreAsMany(const std::vector<bool>& subsetRows, ExpressionError* error) const {
    if (subsetRows.size() == rows()) return true;
    *error = {"the subset has " + std::to_string(subsetRows.size()) + " rows, the table has " + std::to_string(rows()), 0, 0};
    return false;
}

// (a name is a column's or a subset's, never both)
std::vector<std::string> Table::subsetUsers(std::string_view subsetName) const { return columnUsers(subsetName); }

bool Table::changeSubset(Subset changed, ExpressionError* error) {
    const support::CLocale numbersWithPoints;
    const std::size_t end = changed.expression.size();
    Table made = *this;
    const auto at = std::find_if(made.subsets_.begin(), made.subsets_.end(), [&](const Subset& s) { return s.name == changed.name; });
    if (at == made.subsets_.end()) return *error = {"there is no subset '" + changed.name + "'", 0, 0}, false;
    const std::string changedName = changed.name, expression = changed.expression;
    *at = std::move(changed);
    std::string why;
    // (before anything is computed, which would not end)
    if (!TableMaker(&made).checkOrder(&why)) return *error = {why.find("itself") == why.npos ? why : "'" + changedName + "' would be made of itself", 0, end}, false;
    // Each is one deeper than the deepest that it uses, whatever their order
    for (Subset& s : made.subsets_) s.depth = 0;
    for (bool settled = false; !settled;) {
        settled = true;
        for (Subset& s : made.subsets_) {
            int depth = 0;
            for (const std::string& used : tables::namesIn(s.expression, made))
                if (const Subset* of = made.subset(used)) depth = std::max(depth, of->depth + 1);
            if (depth > kDeepest) return tooDeep(expression, error);
            if (depth != s.depth) s.depth = depth, settled = false;
        }
    }
    if (!TableMaker(&made).compute(changedName, &why)) return *error = {why, 0, end}, false;
    *this = std::move(made);
    return true;
}

bool Table::setSubset(const std::string& subsetName, const std::string& expression, ExpressionError* error) {
    if (!conditionDepth(expression, *this, error)) return false;
    Subset changed;
    changed.name = subsetName;
    changed.expression = expression;
    return changeSubset(std::move(changed), error);
}

bool Table::setSubset(const std::string& subsetName, const std::vector<bool>& subsetRows, ExpressionError* error) {
    if (!rowsAreAsMany(subsetRows, error)) return false;
    Subset changed;
    changed.name = subsetName;
    changed.rows = subsetRows;
    return changeSubset(std::move(changed), error);
}

bool Table::renameSubset(const std::string& subsetName, const std::string& newName, ExpressionError* error) {
    const support::CLocale numbersWithPoints;
    if (!subset(subsetName)) return *error = {"there is no subset '" + subsetName + "'", 0, 0}, false;
    if (newName == subsetName) return true;
    if (!subsetNameIsFree(newName, error)) return false;
    const Table before = *this;  // (the conditions are read with the names they were written with)
    for (Named& c : columns_) c.expression = tables::withSubsetRenamed(c.expression, before, subsetName, newName);
    for (Subset& s : subsets_) {
        s.expression = tables::withSubsetRenamed(s.expression, before, subsetName, newName);
        if (s.name == subsetName) s.name = newName;
    }
    return true;
}

bool Table::removeSubset(const std::string& subsetName, std::string* error) {
    const auto at = std::find_if(subsets_.begin(), subsets_.end(), [&](const Subset& s) { return s.name == subsetName; });
    if (at == subsets_.end()) return *error = "there is no subset '" + subsetName + "'", false;
    std::string users;
    for (const std::string& user : subsetUsers(subsetName)) users += (users.empty() ? "'" : ", '") + user + "'";
    if (!users.empty()) return *error = "'" + subsetName + "' is used by " + users, false;
    subsets_.erase(at);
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
