// The columns and expressions of tables that a figure file refers to, replaced by their values.
#include "axes/dates.hpp"
#include "model/figure_model.hpp"
#include "support/json_writer.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <map>

namespace calculate_plot::model {

using support::Json;

bool namesAColumn(const std::string& member) { return member == "column" || member == "x" || member == "y" || member == "z"; }

bool isTableReference(const Json& v) {
    return v.isObject() && !v.members().empty() && (v.members()[0].first == "$column" || v.members()[0].first == "$expr" || v.members()[0].first == "$grid");
}

namespace {

constexpr std::size_t kCells = 4000000;  // of a grid, at most

bool holdsReference(const Json& v) {
    if (isTableReference(v)) return true;
    return std::any_of(v.items().begin(), v.items().end(), holdsReference) ||
           std::any_of(v.members().begin(), v.members().end(), [](const auto& m) { return holdsReference(m.second); });
}

// Calls `replace`, which may refuse, for every reference in *v
template <typename Replace> bool replaceReferences(Json* v, const Replace& replace, std::string* error) {
    if (isTableReference(*v)) return replace(v, error);
    if (!holdsReference(*v)) return true;  // (large data are not copied)
    if (v->isArray()) {
        std::vector<Json> items = v->items();
        for (Json& item : items)
            if (!replaceReferences(&item, replace, error)) return false;
        *v = Json::array(std::move(items));
    } else {
        auto members = v->members();
        for (auto& member : members)
            if (!replaceReferences(&member.second, replace, error)) return false;
        *v = Json::object(std::move(members));
    }
    return true;
}

template <typename Replace> bool replaceInCalls(std::vector<Call>* calls, const Replace& replace, std::string* error) {
    std::string why;
    for (Call& call : *calls) {
        for (Json& a : call.args)
            if (!replaceReferences(&a, replace, &why)) return *error = call.method + ": " + why, false;
        for (auto& [key, value] : call.kwargs)
            if (!replaceReferences(&value, replace, &why)) return *error = call.method + " " + key + ": " + why, false;
        if (!replaceInCalls(&call.calls, replace, error)) return false;
    }
    return true;
}

const Table* tableNamed(const std::string& name, const std::vector<Table>* tables) {
    const Table* found = nullptr;
    if (tables)
        for (const Table& t : *tables)
            if (t.name == name) found = &t;
    return found;
}

class Resolver {
public:
    explicit Resolver(const std::vector<Table>* tables) : tables_(tables) {}

private:
    const std::vector<Table>* tables_;
    std::map<std::pair<std::string, std::string>, std::vector<bool>> rows_;  // by table and subset

public:
    bool replace(Json* v, std::string* error) {
        const bool isColumn = v->members()[0].first == "$column", isGrid = v->members()[0].first == "$grid";
        const Json& reference = v->members()[0].second;
        const std::string tableName = reference.find("table")->asString();
        const Table* table = tableNamed(tableName, tables_);
        if (!table) return *error = "there is no table '" + tableName + "'", false;
        ExpressionError why;
        const auto fail = [&](const std::string& of) { return *error = "table '" + tableName + "', " + of + ": " + why.message, false; };

        std::optional<Column> computed;
        const Column* column = nullptr;
        if (isGrid) {  // (its columns: below)
        } else if (isColumn) {
            const std::string name = reference.find("column")->asString();
            column = table->column(name);
            if (!column) return *error = "table '" + tableName + "' has no column '" + name + "'", false;
        } else {
            const std::string expression = reference.find("expression")->asString();
            computed = evaluateExpression(expression, *table, &why);
            if (!computed) return fail("expression " + expression);
            column = &*computed;
        }
        const std::vector<bool>* mask = nullptr;
        if (const Json* subset = reference.find("subset")) {
            auto known = rows_.find({tableName, subset->asString()});
            if (known == rows_.end()) {
                auto rows = subsetRows(*table, subset->asString(), &why);
                if (!rows) return fail("subset " + subset->asString());
                known = rows_.emplace(std::make_pair(tableName, subset->asString()), std::move(*rows)).first;
            }
            mask = &known->second;
        }
        return isGrid ? grid(*table, mask, reference, v, error) : values(*column, mask, v, error);
    }

private:

    static Json number(double v) {
        return std::isfinite(v) ? Json::real(v) : Json::object({{"$float", Json::string(std::isnan(v) ? "nan" : v > 0 ? "inf" : "-inf")}});
    }

    // The matrix that the rows are the cells of, or the positions of its columns or rows. Of two rows for one cell the last counts, as in NumPy.
    static bool grid(const Table& table, const std::vector<bool>* mask, const Json& reference, Json* out, std::string* error) {
        const std::string x = reference.find("x")->asString(), y = reference.find("y")->asString();
        const Json *axis = reference.find("axis"), *z = reference.find("z");
        std::vector<double> xs, ys, zs;
        const auto read = [&](const std::string& name, std::vector<double>* to) {
            const Column* c = table.column(name);
            if (!c) return *error = "table '" + table.name + "' has no column '" + name + "'", false;
            if (c->type() == ColumnType::Text || c->type() == ColumnType::Time)
                return *error = "table '" + table.name + "', column " + name + ": a grid is made of numbers, not of " + (c->type() == ColumnType::Text ? "text" : "times"), false;
            for (std::size_t row = 0; row < c->size(); ++row)
                to->push_back(c->missing(row) ? std::nan("") : c->type() == ColumnType::Integer ? double(c->integer(row)) : c->type() == ColumnType::Real ? c->real(row) : double(c->boolean(row)));
            return true;
        };
        if (!read(x, &xs) || !read(y, &ys) || (z && !read(z->asString(), &zs))) return false;
        const auto placed = [&](std::size_t row) { return (!mask || (*mask)[row]) && std::isfinite(xs[row]) && std::isfinite(ys[row]); };
        const auto positions = [&](const std::vector<double>& of) {
            std::vector<double> all;
            for (std::size_t row = 0; row < of.size(); ++row)
                if (placed(row)) all.push_back(of[row]);
            std::sort(all.begin(), all.end());
            all.erase(std::unique(all.begin(), all.end()), all.end());
            return all;
        };
        const std::vector<double> columns = positions(xs), rows = positions(ys);
        const std::string where = "table '" + table.name + "': ";
        if (columns.empty()) return *error = where + "no row has a place on the grid of " + x + " and " + y, false;
        if (columns.size() > kCells / rows.size())
            return *error = where + "a grid of " + x + " and " + y + " would have " + std::to_string(rows.size()) + " x " + std::to_string(columns.size()) + " cells, more than " + std::to_string(kCells), false;
        std::vector<Json> data;
        if (axis) {
            for (const double v : axis->asString() == "x" ? columns : rows) data.push_back(Json::real(v));
        } else {
            std::vector<double> values(rows.size() * columns.size(), std::nan(""));
            const auto place = [](const std::vector<double>& all, double v) { return std::size_t(std::lower_bound(all.begin(), all.end(), v) - all.begin()); };
            for (std::size_t row = 0; row < zs.size(); ++row)
                if (placed(row)) values[place(rows, ys[row]) * columns.size() + place(columns, xs[row])] = zs[row];
            for (std::size_t i = 0; i < rows.size(); ++i) {
                std::vector<Json> line;
                for (std::size_t j = 0; j < columns.size(); ++j) line.push_back(number(values[i * columns.size() + j]));
                data.push_back(Json::array(std::move(line)));
            }
        }
        *out = Json::object({{"$array", Json::object({{"dtype", Json::string("float64")}, {"data", Json::array(std::move(data))}})}});
        return true;
    }

    // The values as the figure file would write them. A missing number is NaN (which makes whole numbers real ones, as
    // in NumPy), a missing condition false and a missing text empty.
    static bool values(const Column& column, const std::vector<bool>* mask, Json* out, std::string* error) {
        std::vector<Json> items;
        const auto taken = [&](std::size_t row) { return !mask || (*mask)[row]; };
        bool anyMissing = false;
        for (std::size_t row = 0; row < column.size() && !anyMissing; ++row) anyMissing = taken(row) && column.missing(row);
        for (std::size_t row = 0; row < column.size(); ++row) {
            if (!taken(row)) continue;
            switch (column.type()) {
            case ColumnType::Integer:
                items.push_back(!anyMissing ? Json::integer(column.integer(row)) : number(column.missing(row) ? std::nan("") : double(column.integer(row))));
                break;
            case ColumnType::Real: items.push_back(number(column.real(row))); break;
            case ColumnType::Boolean: items.push_back(Json::boolean(column.boolean(row))); break;
            case ColumnType::Text: items.push_back(Json::string(std::string(column.text(row)))); break;
            case ColumnType::Time: {
                if (column.missing(row)) return *error = "a column of times with missing ones is not supported yet", false;
                if (column.time(row) % 1000 != 0) return *error = "times finer than a microsecond are not supported yet", false;
                std::string text;
                if (!isoTime(column.time(row) / 1000, &text)) return *error = "a time cannot be drawn", false;
                items.push_back(Json::object({{"$datetime", Json::string(std::move(text))}}));
            }
            }
        }
        *out = Json::array(std::move(items));
        return true;
    }

    // YYYY-MM-DDTHH:MM:SS[.ffffff] of microseconds since 1970
    static bool isoTime(long long microseconds, std::string* out) {
        constexpr long long kDay = 86400000000LL;
        long long days = microseconds / kDay, rest = microseconds % kDay;
        if (rest < 0) rest += kDay, --days;
        axes::dates::DateTime t;
        std::string error;
        if (!axes::dates::num2date(double(days), &t, &error)) return false;
        t.hour = int(rest / 3600000000LL);
        t.minute = int(rest / 60000000 % 60);
        t.second = int(rest / 1000000 % 60);
        t.microsecond = int(rest % 1000000);
        *out = axes::dates::isoFormat(t);
        return true;
    }
};

}  // namespace

bool resolveTables(Json* value, const std::vector<Table>& tables, std::string* error) { return Resolver(&tables).replace(value, error); }

bool resolveTables(Figure* figure, const std::vector<Table>* tables, std::string* error) {
    Resolver resolver(tables);
    return replaceInCalls(&figure->calls, [&](Json* v, std::string* why) { return resolver.replace(v, why); }, error);
}

tables::TableCode codeOfTables(Figure* figure, const std::vector<Table>& tables, TableData data) {
    std::set<std::string> names;
    const std::function<void(const std::vector<Call>&)> collect = [&](const std::vector<Call>& calls) {
        for (const Call& call : calls) names.insert(call.as.begin(), call.as.end()), collect(call.calls);
    };
    collect(figure->calls);
    tables::TableCode code(data, std::move(names));
    const auto replace = [&](Json* v, std::string*) {
        const Json& reference = v->members()[0].second;
        const Table& table = *tableNamed(reference.find("table")->asString(), &tables);
        const std::string subset = reference.find("subset") ? reference.find("subset")->asString() : "";
        if (const Json* x = reference.find("x")) {
            const Json *axis = reference.find("axis"), *z = reference.find("z");
            *v = Json::object({{"$ref", Json::string(code.grid(table, x->asString(), reference.find("y")->asString(), axis ? axis->asString() : "", z ? z->asString() : "", subset))}});
            return true;
        }
        const Json* column = reference.find("column");
        // (a "$ref" is written as it is)
        *v = Json::object({{"$ref", Json::string(column ? code.column(table, column->asString(), subset)
                                                        : code.expression(table, reference.find("expression")->asString(), subset))}});
        return true;
    };
    std::string none;
    replaceInCalls(&figure->calls, replace, &none);
    return code;
}

}  // namespace calculate_plot::model
