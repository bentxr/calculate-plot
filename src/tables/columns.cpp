// Changes to the columns of a table, and to what is made of them.
#include "support/c_locale.hpp"
#include "tables/expression.hpp"
#include "tables/table_maker.hpp"

#include <algorithm>
#include <map>
#include <set>

namespace calculate_plot {

bool TableMaker::order(std::vector<Made>* sorted, std::string* error) const {
    std::vector<Made> left;
    for (const Table::Named& c : t_.columns_)
        if (!c.expression.empty()) left.push_back({c.name, c.expression, false, {}});
    for (const Subset& s : t_.subsets_)
        if (!s.expression.empty()) left.push_back({s.name, s.expression, true, {}});
    std::map<std::string, int> depths;  // of those sorted; and of the others, -1
    for (const Made& m : left) depths[m.name] = -1;
    for (Made& m : left) {
        m.uses = tables::namesIn(m.expression, t_);
        m.uses.erase(std::remove_if(m.uses.begin(), m.uses.end(), [&](const std::string& name) { return !depths.count(name); }), m.uses.end());
    }
    // Each round takes those whose parts are all sorted: as many rounds as the deepest needs, which is limited.
    while (!left.empty()) {
        std::vector<Made> later;
        std::map<std::string, int> found;
        for (Made& m : left) {
            int depth = 1;
            for (const std::string& name : m.uses) depth = depths[name] < 0 || depth < 0 ? -1 : std::max(depth, depths[name] + 1);
            if (depth < 0) {
                later.push_back(std::move(m));
                continue;
            }
            if (!m.isSubset && depth > kDeepest) return *error = "too many columns are made of one another", false;
            found[m.name] = depth;
            sorted->push_back(std::move(m));
        }
        if (found.empty()) return *error = "'" + later[0].name + "' would be made of itself", false;
        for (const auto& [name, depth] : found) depths[name] = depth;
        left = std::move(later);
    }
    return true;
}

bool TableMaker::checkOrder(std::string* error) {
    std::vector<Made> sorted;
    return order(&sorted, error);
}

void TableMaker::set(const std::string& columnName, Column column) { t_.columns_[t_.indexOf(columnName)].column = std::make_shared<const Column>(std::move(column)); }

bool TableMaker::setMade(const std::string& columnName, const std::string& expression, std::string* error) {
    ExpressionError why;
    const auto type = checkExpression(expression, t_, &why);
    if (!type) return *error = why.message, false;
    Table::Named& c = t_.columns_[t_.indexOf(columnName)];
    if (*type != c.column->type())
        return *error = std::string("its expression makes ") + tables::described(*type) + ", not " + tables::described(c.column->type()), false;
    c.expression = expression;
    return true;
}

bool TableMaker::compute(const std::string& changed, std::string* error) {
    std::vector<Made> sorted;
    if (!order(&sorted, error)) return false;
    std::set<std::string> others = {changed};
    for (const Made& m : sorted) {
        const std::vector<std::string> names = tables::namesIn(m.expression, t_);
        if (std::none_of(names.begin(), names.end(), [&](const std::string& name) { return others.count(name) > 0; })) continue;
        others.insert(m.name);
        ExpressionError why;
        const auto fail = [&](const std::string& message) { return *error = "'" + m.name + "': " + message, false; };
        if (m.isSubset) {
            const auto type = checkExpression(m.expression, t_, &why);
            if (!type) return fail(why.message);
            if (*type != ColumnType::Boolean) return fail(std::string("a subset needs a condition, not ") + tables::described(*type));
            continue;
        }
        auto column = evaluateExpression(m.expression, t_, &why);
        if (!column) return fail(why.message);
        column->unit = t_.column(m.name)->unit;
        column->description = t_.column(m.name)->description;
        set(m.name, std::move(*column));
    }
    return true;
}

bool TableMaker::makeAll(const Table& before, std::string* error) {
    ExpressionError why;
    const auto fail = [&](const std::string& name) { return *error = "'" + name + "': " + why.message, false; };
    for (const Subset& s : before.subsets_)
        if (s.expression.empty() && !t_.addSubset(s.name, s.rows, &why)) return fail(s.name);
    Table old = before;
    std::vector<Made> sorted;
    if (!TableMaker(&old).order(&sorted, error)) return false;
    for (const Made& m : sorted)
        if (!(m.isSubset ? t_.addSubset(m.name, m.expression, &why) : t_.addDerivedColumn(m.name, m.expression, &why))) return fail(m.name);
    for (const Table::Named& c : before.columns_) {
        const Column* now = t_.column(c.name);
        if (now && now->unit.empty() && now->description.empty() && !(c.column->unit.empty() && c.column->description.empty()))
            t_.describeColumn(c.name, c.column->unit, c.column->description);
    }
    if (t_.parameters.empty()) t_.parameters = before.parameters;
    // in the order they had, and what is new after them
    std::map<std::string, std::size_t> places;
    for (const Table::Named& c : before.columns_) places.emplace(c.name, places.size());
    const auto placeOf = [&](const std::string& name) { return places.count(name) ? places[name] : before.columns_.size(); };
    std::stable_sort(t_.columns_.begin(), t_.columns_.end(), [&](const Table::Named& a, const Table::Named& b) { return placeOf(a.name) < placeOf(b.name); });
    places.clear();
    for (const Subset& s : before.subsets_) places.emplace(s.name, places.size());
    std::stable_sort(t_.subsets_.begin(), t_.subsets_.end(), [&](const Subset& a, const Subset& b) { return places[a.name] < places[b.name]; });
    return true;
}

bool Table::addDerivedColumn(const std::string& columnName, const std::string& expression, ExpressionError* error) {
    const support::CLocale numbersWithPoints;
    if (columns_.empty()) return *error = {"the table has no rows to compute a column for", 0, 0}, false;
    auto column = evaluateExpression(expression, *this, error);
    std::string why;
    if (!column) return false;
    Table made = *this;
    if (!made.addColumn(columnName, std::move(*column), &why)) return *error = {why, 0, 0}, false;
    made.columns_.back().expression = expression;
    if (!TableMaker(&made).checkOrder(&why)) return *error = {why, 0, expression.size()}, false;
    *this = std::move(made);
    return true;
}

std::string Table::columnExpression(std::string_view columnName) const {
    const std::size_t i = indexOf(columnName);
    return i == columns_.size() ? std::string() : columns_[i].expression;
}

bool Table::setColumnExpression(std::string_view columnName, const std::string& expression, ExpressionError* error) {
    const support::CLocale numbersWithPoints;
    const std::string changed(columnName);
    const auto fail = [&](const std::string& message) { return *error = {message, 0, expression.size()}, false; };
    if (columnExpression(changed).empty()) return fail("'" + changed + "' is not a column made by an expression");
    if (!checkExpression(expression, *this, error)) return false;
    Table made = *this;
    Named& c = made.columns_[indexOf(changed)];
    c.expression = expression;
    std::string why;
    if (!TableMaker(&made).checkOrder(&why)) return fail(why.find("itself") == why.npos ? why : "'" + changed + "' would be made of itself");
    auto column = evaluateExpression(expression, made, error);
    if (!column) return false;
    column->unit = c.column->unit;
    column->description = c.column->description;
    c.column = std::make_shared<const Column>(std::move(*column));
    if (!TableMaker(&made).compute(changed, &why)) return fail(why);
    *this = std::move(made);
    return true;
}

bool Table::renameColumn(const std::string& columnName, const std::string& newName, std::string* error) {
    const support::CLocale numbersWithPoints;
    const std::size_t i = indexOf(columnName);
    if (i == columns_.size()) return *error = "there is no column '" + columnName + "'", false;
    if (newName == columnName) return true;
    if (newName.empty()) return *error = "a column needs a name", false;
    if (column(newName)) return *error = "the table already has a column '" + newName + "'", false;
    if (subset(newName)) return *error = "the table already has a subset '" + newName + "'", false;
    const Table before = *this;  // (the expressions are read with the names they were written with)
    for (Named& c : columns_) c.expression = tables::withColumnRenamed(c.expression, before, columnName, newName);
    for (Subset& s : subsets_) s.expression = tables::withColumnRenamed(s.expression, before, columnName, newName);
    columns_[i].name = newName;
    return true;
}

bool Table::replaceColumn(std::string_view columnName, Column column, std::string* error) {
    const support::CLocale numbersWithPoints;
    const std::string changed(columnName);
    const std::size_t i = indexOf(changed);
    if (i == columns_.size()) return *error = "there is no column '" + changed + "'", false;
    if (!columns_[i].expression.empty()) return *error = "'" + changed + "' holds what its expression makes", false;
    if (column.size() != rows())
        return *error = "column '" + changed + "' has " + std::to_string(column.size()) + " rows, the table has " + std::to_string(rows()), false;
    Table made = *this;
    made.columns_[i].column = std::make_shared<const Column>(std::move(column));
    if (!TableMaker(&made).compute(changed, error)) return false;
    *this = std::move(made);
    return true;
}

std::vector<std::string> Table::columnUsers(std::string_view columnName) const {
    const support::CLocale numbersWithPoints;
    std::vector<std::string> users;
    const auto look = [&](const std::string& user, const std::string& expression) {
        const std::vector<std::string> names = tables::namesIn(expression, *this);
        if (std::find(names.begin(), names.end(), columnName) != names.end()) users.push_back(user);
    };
    for (const Named& c : columns_) look(c.name, c.expression);
    for (const Subset& s : subsets_) look(s.name, s.expression);
    return users;
}

bool Table::removeColumn(const std::string& columnName, std::string* error) {
    const std::size_t i = indexOf(columnName);
    if (i == columns_.size()) return *error = "there is no column '" + columnName + "'", false;
    std::string users;
    for (const std::string& user : columnUsers(columnName)) users += (users.empty() ? "'" : ", '") + user + "'";
    if (!users.empty()) return *error = "'" + columnName + "' is used by " + users, false;
    columns_.erase(columns_.begin() + std::ptrdiff_t(i));
    return true;
}

bool Table::moveColumn(std::string_view columnName, std::size_t place) {
    const std::size_t i = indexOf(columnName);
    if (i == columns_.size()) return false;
    Named moved = std::move(columns_[i]);
    columns_.erase(columns_.begin() + std::ptrdiff_t(i));
    columns_.insert(columns_.begin() + std::ptrdiff_t(std::min(place, columns_.size())), std::move(moved));
    return true;
}

bool Table::makeAsIn(const Table& before, std::string* error) {
    const support::CLocale numbersWithPoints;
    Table made = *this;
    if (!TableMaker(&made).makeAll(before, error)) return false;
    *this = std::move(made);
    return true;
}

}  // namespace calculate_plot
