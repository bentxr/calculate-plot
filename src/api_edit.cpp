// The public API's editing of figure files (include/calculate-plot/calculate-plot.hpp).
#include "calculate-plot/calculate-plot.hpp"

#include "engine/engine.hpp"
#include "model/figure_model.hpp"
#include "rc/rc_params.hpp"
#include "rc/styles.hpp"
#include "support/c_locale.hpp"
#include "support/json.hpp"
#include "support/json_writer.hpp"
#include "tables/expression.hpp"

#include <algorithm>
#include <functional>
#include <set>

namespace calculate_plot {

namespace {

using support::Json;

std::optional<Json> parseValue(const std::string& text, std::string* error) {
    support::JsonError e;
    auto v = support::parseJson(text, &e);
    if (!v) *error = "the value is not valid JSON: " + e.message;
    return v;
}

// The document and its calls, or nothing and why
struct Document {
    Json root;
    std::vector<Json> calls;
};

std::optional<Document> open(std::string_view figureFile, std::string* error) {
    std::string why;
    if (!model::parseFigure(figureFile, &why)) return *error = why, std::nullopt;
    Document d;
    d.root = *support::parseJson(figureFile, nullptr);
    d.calls = d.root.find("calls")->items();
    return d;
}

// The root of an object a call names: "ax" of "ax", "axs" of "axs[0, 1]", "ax" of "ax.yaxis"
std::string rootName(const std::string& on) { return on.substr(0, on.find_first_of("[.")); }

void namesOf(const Json& value, std::vector<std::string>* refs) {  // the {"$ref": name} values within
    if (value.isObject()) {
        if (const Json* r = value.find("$ref"); r && r->isString() && value.members().size() == 1) refs->push_back(r->asString());
        for (const auto& m : value.members()) namesOf(m.second, refs);
    } else if (value.isArray()) {
        for (const Json& x : value.items()) namesOf(x, refs);
    }
}

// The document with these calls, checked: a figure file whose calls use only objects earlier calls named
std::string close(const Document& d, const std::vector<Json>& calls, std::string* error) {
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& [key, value] : d.root.members()) members.emplace_back(key, key == "calls" ? Json::array(calls) : value);
    const std::string text = support::toJsonText(Json::object(std::move(members)));
    std::string why;
    if (!model::parseFigure(text, &why)) return *error = why, std::string();
    std::set<std::string> named = {"colors", "mtri", "plt"};  // (the modules calls may be on)
    // the names a call uses that no earlier one gives, the calls of a with block in their order; then its own names
    const std::function<std::string(const Json&)> unknown = [&](const Json& call) {
        std::vector<std::string> used;
        if (const Json* on = call.find("on"); on && on->isString() && !on->asString().empty()) used.push_back(rootName(on->asString()));
        if (const Json* a = call.find("args")) namesOf(*a, &used);
        if (const Json* k = call.find("kwargs")) namesOf(*k, &used);
        for (const std::string& name : used)
            if (!named.count(name)) return name;
        if (const Json* inside = call.find("calls"))
            for (const Json& c : inside->items())
                if (const std::string name = unknown(c); !name.empty()) return name;
        if (const Json* as = call.find("as")) {
            if (as->isString()) named.insert(as->asString());
            for (const Json& n : as->items()) named.insert(n.asString());
        }
        return std::string();
    };
    for (std::size_t i = 0; i < calls.size(); ++i)
        if (const std::string name = unknown(calls[i]); !name.empty())
            return *error = "call " + std::to_string(i) + " uses " + name + ", which no earlier call names", std::string();
    error->clear();
    return text;
}

// What a reference to a table says: {"table": name, ...} of {"$column": ...} and {"$expr": ...}, or nothing for another value
const Json* referenceIn(const Json& value) {
    if (!value.isObject() || value.members().empty() || (value.members()[0].first != "$column" && value.members()[0].first != "$expr")) return nullptr;
    return &value.members()[0].second;
}

std::string textIn(const Json& reference, const char* key) {
    const Json* text = reference.find(key);
    return text && text->isString() ? text->asString() : std::string();
}

using Visit = std::function<void(const Json& reference)>;
void visitReferences(const Json& value, const Visit& visit) {
    if (const Json* reference = referenceIn(value)) return visit(*reference);
    for (const Json& x : value.items()) visitReferences(x, visit);
    for (const auto& m : value.members()) visitReferences(m.second, visit);
}

using Refers = std::function<bool(const Json& reference)>;
bool anyRefers(const Json& value, const Refers& refers) {
    bool any = false;
    visitReferences(value, [&](const Json& r) { any = any || refers(r); });
    return any;
}

// The value with the references that `refers` picks changed, member by member
using Change = std::function<std::string(const std::string& key, const std::string& text)>;
Json changed(const Json& value, const Refers& refers, const Change& change) {
    if (!anyRefers(value, refers)) return value;  // (large data are not copied)
    if (value.isArray()) {
        std::vector<Json> items;
        for (const Json& x : value.items()) items.push_back(changed(x, refers, change));
        return Json::array(std::move(items));
    }
    std::vector<std::pair<std::string, Json>> members;
    if (const Json* reference = referenceIn(value)) {
        for (const auto& m : reference->members()) members.emplace_back(m.first, Json::string(change(m.first, m.second.asString())));
        return Json::object({{value.members()[0].first, Json::object(std::move(members))}});
    }
    for (const auto& m : value.members()) members.emplace_back(m.first, changed(m.second, refers, change));
    return Json::object(std::move(members));
}

Refers toTable(const std::string& table) {
    return [table](const Json& r) { return textIn(r, "table") == table; };
}

// The columns of `table` that a reference to it names
std::vector<std::string> columnsOf(const Json& reference, const Table& table) {
    std::vector<std::string> names;
    if (const Json* column = reference.find("column")) names.push_back(column->asString());
    for (const char* key : {"expression", "subset"})
        for (const std::string& name : tables::namesIn(textIn(reference, key), table))
            if (table.column(name)) names.push_back(name);
    return names;
}

Refers toColumn(const Table& table, const std::string& column) {
    return [&table, column](const Json& r) {
        if (textIn(r, "table") != table.name) return false;
        const std::vector<std::string> names = columnsOf(r, table);
        return std::find(names.begin(), names.end(), column) != names.end();
    };
}

void addOnce(const std::string& name, std::vector<std::string>* names) {
    if (std::find(names->begin(), names->end(), name) == names->end()) names->push_back(name);
}

// The call's object with one member replaced, added (last) or removed (nullopt)
Json withMember(const Json& call, const std::string& key, std::optional<Json> value) {
    std::vector<std::pair<std::string, Json>> members;
    bool done = false;
    for (const auto& m : call.members()) {
        if (m.first != key) {
            members.push_back(m);
        } else if (value) {
            members.emplace_back(key, *value);
            done = true;
        }
    }
    if (value && !done) members.emplace_back(key, *value);
    return Json::object(std::move(members));
}

}  // namespace

std::vector<FigureCall> figureCalls(std::string_view figureFile, std::string* error) {
    const support::CLocale cLocale;
    const auto d = open(figureFile, error);
    if (!d) return {};
    std::vector<FigureCall> out;
    for (const Json& c : d->calls) {
        FigureCall f;
        if (const Json* on = c.find("on")) f.on = on->asString();
        f.method = c.find("call")->asString();
        if (const Json* a = c.find("args"))
            for (const Json& x : a->items()) f.arguments.push_back(support::toJsonText(x));
        if (const Json* k = c.find("kwargs"))
            for (const auto& [name, x] : k->members()) f.keywords.emplace_back(name, support::toJsonText(x));
        if (const Json* as = c.find("as")) {
            if (as->isString()) f.as.push_back(as->asString());
            for (const Json& n : as->items()) f.as.push_back(n.asString());
        }
        out.push_back(std::move(f));
    }
    error->clear();
    return out;
}

std::string setKeyword(std::string_view figureFile, std::size_t call, const std::string& name, const std::string& value,
                       const std::vector<std::string>& aliases, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    if (call >= d->calls.size()) return *error = "the figure file has no call " + std::to_string(call), std::string();
    std::optional<Json> v;
    if (!value.empty() && !(v = parseValue(value, error))) return std::string();
    std::vector<std::pair<std::string, Json>> kwargs;
    bool placed = false;
    if (const Json* k = d->calls[call].find("kwargs")) {
        for (const auto& [key, x] : k->members()) {
            const bool same = key == name || std::find(aliases.begin(), aliases.end(), key) != aliases.end();
            if (!same) kwargs.emplace_back(key, x);
            else if (v && !placed) kwargs.emplace_back(name, *v), placed = true;
        }
    }
    if (v && !placed) kwargs.emplace_back(name, *v);
    auto calls = d->calls;
    calls[call] = withMember(calls[call], "kwargs", kwargs.empty() ? std::nullopt : std::optional<Json>(Json::object(std::move(kwargs))));
    // (the members keep the figure file's order: on, call, args, kwargs, as)
    if (const Json* as = calls[call].find("as")) {
        const Json name_ = *as;
        calls[call] = withMember(withMember(calls[call], "as", std::nullopt), "as", name_);
    }
    return close(*d, calls, error);
}

std::string setArgument(std::string_view figureFile, std::size_t call, std::size_t position, const std::string& value, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    if (call >= d->calls.size()) return *error = "the figure file has no call " + std::to_string(call), std::string();
    const auto v = parseValue(value, error);
    if (!v) return std::string();
    std::vector<Json> args;
    if (const Json* a = d->calls[call].find("args")) args = a->items();
    if (position > args.size())
        return *error = "call " + std::to_string(call) + " has " + std::to_string(args.size()) + " arguments: argument " + std::to_string(position) +
                        " cannot be set",
               std::string();
    if (position == args.size()) args.push_back(*v);
    else args[position] = *v;
    auto calls = d->calls;
    const bool had = calls[call].find("args") != nullptr;
    calls[call] = withMember(calls[call], "args", Json::array(std::move(args)));
    if (!had) {  // args go after the method's name
        std::vector<std::pair<std::string, Json>> members;
        for (const auto& m : calls[call].members())
            if (m.first != "args") members.push_back(m);
        std::vector<std::pair<std::string, Json>> ordered;
        for (const auto& m : members) {
            ordered.push_back(m);
            if (m.first == "call") ordered.emplace_back("args", *calls[call].find("args"));
        }
        calls[call] = Json::object(std::move(ordered));
    }
    return close(*d, calls, error);
}

std::string appendCall(std::string_view figureFile, const std::string& callText, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    const auto c = parseValue(callText, error);
    if (!c) return std::string();
    auto calls = d->calls;
    calls.push_back(*c);
    return close(*d, calls, error);
}

std::string removeCall(std::string_view figureFile, std::size_t call, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    if (call >= d->calls.size()) return *error = "the figure file has no call " + std::to_string(call), std::string();
    auto calls = d->calls;
    calls.erase(calls.begin() + std::ptrdiff_t(call));
    return close(*d, calls, error);
}

namespace {

std::string withChanged(std::string_view figureFile, const Refers& refers, const Change& change, std::string* error) {
    const auto d = open(figureFile, error);
    if (!d) return std::string();
    std::vector<Json> calls;
    for (const Json& call : d->calls) calls.push_back(changed(call, refers, change));
    return close(*d, calls, error);
}

// The figure without the calls that hold such a reference, and without those that use an object those calls made
std::string withoutCalls(std::string_view figureFile, const Refers& refers, std::string* error) {
    const auto d = open(figureFile, error);
    if (!d) return std::string();
    std::set<std::string> gone;  // the names of what is no longer made
    const std::function<std::vector<Json>(const std::vector<Json>&)> kept = [&](const std::vector<Json>& calls) {
        std::vector<Json> out;
        for (const Json& call : calls) {
            std::vector<std::string> used;
            bool goes = false;
            if (const Json* on = call.find("on"); on && on->isString()) used.push_back(rootName(on->asString()));
            for (const char* part : {"args", "kwargs"})
                if (const Json* values = call.find(part)) goes = goes || anyRefers(*values, refers), namesOf(*values, &used);
            goes = goes || std::any_of(used.begin(), used.end(), [&](const std::string& n) { return gone.count(n) > 0; });
            if (const Json* as = call.find("as")) {
                std::vector<std::string> names;
                if (as->isString()) names.push_back(as->asString());
                for (const Json& n : as->items()) names.push_back(n.asString());
                for (const std::string& n : names) goes ? void(gone.insert(n)) : void(gone.erase(n));  // (a name may be given again)
            }
            if (goes) continue;
            const Json* inside = call.find("calls");
            out.push_back(inside ? withMember(call, "calls", Json::array(kept(inside->items()))) : call);
        }
        return out;
    };
    return close(*d, kept(d->calls), error);
}

}  // namespace

std::vector<std::string> figureTables(std::string_view figureFile, std::string* error) {
    const support::CLocale cLocale;
    std::vector<std::string> tables;
    const auto d = open(figureFile, error);
    if (!d) return tables;
    error->clear();
    for (const Json& call : d->calls) visitReferences(call, [&](const Json& r) { addOnce(textIn(r, "table"), &tables); });
    return tables;
}

std::string renameTable(std::string_view figureFile, const std::string& table, const std::string& name, std::string* error) {
    const support::CLocale cLocale;
    return withChanged(figureFile, toTable(table), [&](const std::string& key, const std::string& text) { return key == "table" ? name : text; }, error);
}

std::string removeTable(std::string_view figureFile, const std::string& table, std::string* error) {
    const support::CLocale cLocale;
    return withoutCalls(figureFile, toTable(table), error);
}

std::vector<std::string> figureColumns(std::string_view figureFile, const Table& table, std::string* error) {
    const support::CLocale cLocale;
    std::vector<std::string> columns;
    const auto d = open(figureFile, error);
    if (!d) return columns;
    error->clear();
    for (const Json& call : d->calls)
        visitReferences(call, [&](const Json& r) {
            if (textIn(r, "table") != table.name) return;
            for (const std::string& name : columnsOf(r, table)) addOnce(name, &columns);
        });
    return columns;
}

std::string renameColumn(std::string_view figureFile, const Table& table, const std::string& column, const std::string& name, std::string* error) {
    const support::CLocale cLocale;
    const Change change = [&](const std::string& key, const std::string& text) {
        if (key == "table") return text;
        if (key == "column") return text == column ? name : text;
        return tables::withColumnRenamed(text, table, column, name);
    };
    return withChanged(figureFile, toColumn(table, column), change, error);
}

std::string removeColumn(std::string_view figureFile, const Table& table, const std::string& column, std::string* error) {
    const support::CLocale cLocale;
    return withoutCalls(figureFile, toColumn(table, column), error);
}

std::vector<std::string> styleNames() {
    const support::CLocale cLocale;
    return rc::styleNames();
}

std::string setStyle(std::string_view figureFile, const std::string& style, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    std::optional<Json> v;
    if (!style.empty()) {
        if (!(v = parseValue(style, error))) return std::string();
        rc::Params probe = rc::Params::defaults();
        if (!rc::useStyle(probe, *v, error)) return *error = "plt.style.use: " + *error, std::string();
    }
    // the style goes after the version, before the rcParams and the calls (the order figure files write)
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& m : d->root.members()) {
        if (m.first == "style") continue;
        members.push_back(m);
        if (m.first == "version" && v) members.emplace_back("style", *v);
    }
    Document styled;
    styled.root = Json::object(std::move(members));
    return close(styled, d->calls, error);
}

std::vector<std::string> axesNames(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    auto figure = model::parseFigure(figureFile, &why);
    if (!figure || !model::resolveTables(&*figure, tables, &why)) return *error = why, std::vector<std::string>();
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    auto names = engine::axesNames(*figure, options, error);
    if (!error->empty()) return {};
    return names;
}

std::string checkFigure(std::string_view figureFile, const std::string& fontDirectory, const std::vector<Table>* tables) {
    const support::CLocale cLocale;
    std::string why;
    auto figure = model::parseFigure(figureFile, &why);
    if (!figure || !model::resolveTables(&*figure, tables, &why)) return why;
    engine::DrawOptions options;
    options.fontDirectory = fontDirectory;
    return engine::runCalls(*figure, options);
}

}  // namespace calculate_plot
