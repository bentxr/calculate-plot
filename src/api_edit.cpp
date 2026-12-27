// The public API's editing of figure files (include/calculate-plot/calculate-plot.hpp).
#include "calculate-plot/calculate-plot.hpp"

#include "colors/colormap.hpp"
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

// The document with these calls, checked: a figure file whose calls use only objects earlier calls named
std::string close(const Document& d, const std::vector<Json>& calls, std::string* error) {
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& [key, value] : d.root.members()) members.emplace_back(key, key == "calls" ? Json::array(calls) : value);
    const std::string text = support::toJsonText(Json::object(std::move(members)));
    std::string why;
    if (!model::parseFigure(text, &why)) return *error = why, std::string();
    std::set<std::string> named = model::callModules();
    named.insert("plt");
    // the names a call uses that no earlier one gives, the calls of a with block in their order; then its own names
    const std::function<std::string(const Json&)> unknown = [&](const Json& call) {
        std::vector<std::string> used;
        if (const Json* on = call.find("on"); on && on->isString() && !on->asString().empty()) used.push_back(model::rootName(on->asString()));
        if (const Json* a = call.find("args")) model::namesIn(*a, &used);
        if (const Json* k = call.find("kwargs")) model::namesIn(*k, &used);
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

// What a reference to a table says: {"table": name, ...} of {"$column": ...}, {"$expr": ...} and {"$grid": ...}, or nothing for another value
const Json* referenceIn(const Json& value) {
    return model::isTableReference(value) ? &value.members()[0].second : nullptr;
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
    for (const auto& [member, value] : reference.members())
        if (model::namesAColumn(member)) names.push_back(value.asString());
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

// The subsets that a reference's expression and its condition name
std::vector<std::string> subsetsOf(const Json& reference, const Table& table) {
    std::vector<std::string> names;
    for (const char* key : {"expression", "subset"})
        for (const std::string& name : tables::namesIn(textIn(reference, key), table))
            if (table.subset(name)) names.push_back(name);
    return names;
}

Refers toSubset(const Table& table, const std::string& subset) {
    return [&table, subset](const Json& r) {
        if (textIn(r, "table") != table.name) return false;
        const std::vector<std::string> names = subsetsOf(r, table);
        return std::find(names.begin(), names.end(), subset) != names.end();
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

namespace {

// Whether a call makes 3D axes: projection="3d", or the same for each panel of plt.subplots
bool makesSolid(const Json& call) {
    const auto isSolid = [](const Json* kwargs) {
        const Json* projection = kwargs ? kwargs->find("projection") : nullptr;
        return projection && projection->isString() && projection->asString() == "3d";
    };
    const Json* kwargs = call.find("kwargs");
    const Json* panels = kwargs ? kwargs->find("subplot_kw") : nullptr;
    const Json* dict = panels ? panels->find("$dict") : nullptr;
    return isSolid(kwargs) || isSolid(dict);
}

}  // namespace

std::vector<FigureCall> figureCalls(std::string_view figureFile, std::string* error) {
    const support::CLocale cLocale;
    const auto d = open(figureFile, error);
    if (!d) return {};
    std::vector<FigureCall> out;
    std::set<std::string> solid;  // the names of 3D axes
    for (const Json& c : d->calls) {
        FigureCall f;
        if (const Json* on = c.find("on")) f.on = on->asString(), f.solid = solid.count(model::rootName(f.on)) > 0;
        f.method = c.find("call")->asString();
        if (const Json* a = c.find("args"))
            for (const Json& x : a->items()) f.arguments.push_back(support::toJsonText(x));
        if (const Json* k = c.find("kwargs"))
            for (const auto& [name, x] : k->members()) f.keywords.emplace_back(name, support::toJsonText(x));
        if (const Json* as = c.find("as")) {
            if (as->isString()) f.as.push_back(as->asString());
            for (const Json& n : as->items()) f.as.push_back(n.asString());
        }
        if (const Json* hidden = c.find("hidden")) f.hidden = hidden->asBool();
        for (std::size_t i = 0; i < f.as.size(); ++i) {
            if (makesSolid(c) && (i > 0 || f.method != "subplots" || !f.on.empty())) solid.insert(f.as[i]);  // (plt.subplots gives the figure first)
            else solid.erase(f.as[i]);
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

namespace {

// The call with these arguments, which go after the method's name; without the member when there are none
Json withArguments(const Json& call, std::vector<Json> args) {
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& m : call.members()) {
        if (m.first != "args") members.push_back(m);
        if (m.first == "call" && !args.empty()) members.emplace_back("args", Json::array(std::move(args)));
    }
    return Json::object(std::move(members));
}

}  // namespace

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
    calls[call] = withArguments(calls[call], std::move(args));
    return close(*d, calls, error);
}

std::string setArguments(std::string_view figureFile, std::size_t call, const std::vector<std::string>& values, std::string* error) {
    const support::CLocale cLocale;
    auto d = open(figureFile, error);
    if (!d) return std::string();
    if (call >= d->calls.size()) return *error = "the figure file has no call " + std::to_string(call), std::string();
    std::vector<Json> args;
    for (const std::string& value : values) {
        const auto v = parseValue(value, error);
        if (!v) return std::string();
        args.push_back(*v);
    }
    auto calls = d->calls;
    calls[call] = withArguments(calls[call], std::move(args));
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

// The figure without the calls that `picked` tells, and without those that use an object those calls made
using Picked = std::function<bool(const Json& call)>;
std::string withoutCalls(const Document& d, const Picked& picked, std::string* error) {
    std::set<std::string> gone;  // the names of what is no longer made
    const std::function<std::vector<Json>(const std::vector<Json>&)> kept = [&](const std::vector<Json>& calls) {
        std::vector<Json> out;
        for (const Json& call : calls) {
            std::vector<std::string> used;
            bool goes = picked(call);
            if (const Json* on = call.find("on"); on && on->isString()) used.push_back(model::rootName(on->asString()));
            for (const char* part : {"args", "kwargs"})
                if (const Json* values = call.find(part)) model::namesIn(*values, &used);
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
    return close(d, kept(d.calls), error);
}

std::string withoutReferences(std::string_view figureFile, const Refers& refers, std::string* error) {
    const auto d = open(figureFile, error);
    if (!d) return std::string();
    const auto refer = [&](const Json& call) {
        const Json *args = call.find("args"), *kwargs = call.find("kwargs");
        return (args && anyRefers(*args, refers)) || (kwargs && anyRefers(*kwargs, refers));
    };
    return withoutCalls(*d, refer, error);
}

// The names a call gives, and those it uses, with the calls of its block
void namesOf(const Json& call, std::vector<std::string>* made, std::vector<std::string>* used) {
    if (const Json* as = call.find("as")) {
        if (as->isString()) made->push_back(as->asString());
        for (const Json& n : as->items()) made->push_back(n.asString());
    }
    if (const Json* on = call.find("on"); on && on->isString()) used->push_back(model::rootName(on->asString()));
    for (const char* part : {"args", "kwargs"})
        if (const Json* values = call.find(part)) model::namesIn(*values, used);
    if (const Json* inside = call.find("calls"))
        for (const Json& c : inside->items()) namesOf(c, made, used);
}

// The file and its call `call`, or nothing and why
std::optional<Document> openAt(std::string_view figureFile, std::size_t call, std::string* error) {
    auto d = open(figureFile, error);
    if (d && call >= d->calls.size()) return *error = "the figure file has no call " + std::to_string(call), std::nullopt;
    return d;
}

}  // namespace

std::string setHidden(std::string_view figureFile, std::size_t call, bool hidden, std::string* error) {
    const support::CLocale cLocale;
    const auto d = openAt(figureFile, call, error);
    if (!d) return std::string();
    auto calls = d->calls;
    calls[call] = withMember(calls[call], "hidden", hidden ? std::optional<Json>(Json::boolean(true)) : std::nullopt);
    return close(*d, calls, error);
}

std::string removeLayer(std::string_view figureFile, std::size_t call, std::string* error) {
    const support::CLocale cLocale;
    const auto d = openAt(figureFile, call, error);
    if (!d) return std::string();
    return withoutCalls(*d, [&](const Json& c) { return &c == &d->calls[call]; }, error);
}

std::string moveCall(std::string_view figureFile, std::size_t call, std::size_t past, std::string* error) {
    const support::CLocale cLocale;
    const auto d = openAt(figureFile, std::max(call, past), error);
    if (!d) return std::string();
    std::vector<Json> calls = d->calls;
    const auto at = [&](std::size_t i) { return calls.begin() + std::ptrdiff_t(i); };
    if (past < call) {
        std::rotate(at(past), at(call), at(call) + 1);
        return close(*d, calls, error);
    }
    std::vector<Json> stay, move;  // of those from the call to the other: move, what uses what the call makes
    std::set<std::string> moved;
    for (std::size_t i = call; i <= past; ++i) {
        std::vector<std::string> made, used;
        namesOf(calls[i], &made, &used);
        const bool goes = i == call || std::any_of(used.begin(), used.end(), [&](const std::string& n) { return moved.count(n) > 0; });
        if (goes) moved.insert(made.begin(), made.end());
        (goes ? move : stay).push_back(calls[i]);
    }
    std::move(move.begin(), move.end(), std::move(stay.begin(), stay.end(), at(call)));
    return close(*d, calls, error);
}

std::string duplicateCall(std::string_view figureFile, std::size_t call, std::string* error) {
    const support::CLocale cLocale;
    const auto d = openAt(figureFile, call, error);
    if (!d) return std::string();
    std::vector<Json> calls = d->calls;
    calls.insert(calls.begin() + std::ptrdiff_t(call) + 1, withMember(calls[call], "as", std::nullopt));
    return close(*d, calls, error);
}

namespace {

// The value with what is named, "ax" or "axs[0, 1].xaxis", under its new name
using Renamed = std::function<std::string(const std::string& name)>;
Json withNames(const Json& value, const Renamed& renamed) {
    if (value.isArray()) {
        std::vector<Json> items;
        for (const Json& x : value.items()) items.push_back(withNames(x, renamed));
        return Json::array(std::move(items));
    }
    if (!value.isObject()) return value;
    std::vector<std::pair<std::string, Json>> members;
    const bool reference = value.members().size() == 1 && value.members()[0].first == "$ref" && value.members()[0].second.isString();
    for (const auto& [key, v] : value.members()) members.emplace_back(key, reference ? Json::string(renamed(v.asString())) : withNames(v, renamed));
    return Json::object(std::move(members));
}

Json callWithNames(const Json& call, const Renamed& renamed) {
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& [key, v] : call.members()) {
        if (key == "on" && v.isString()) {
            members.emplace_back(key, Json::string(renamed(v.asString())));
        } else if (key == "calls") {
            std::vector<Json> inside;
            for (const Json& c : v.items()) inside.push_back(callWithNames(c, renamed));
            members.emplace_back(key, Json::array(std::move(inside)));
        } else {
            std::vector<std::string> used;
            if (key == "args" || key == "kwargs") model::namesIn(v, &used);
            members.emplace_back(key, used.empty() ? v : withNames(v, renamed));  // (large data are not copied)
        }
    }
    return Json::object(std::move(members));
}

// What subplots names the Axes of a panel: ax alone, axs[1] in a row or a column, axs[0, 1] in a grid
std::string panelName(const std::string& base, int rows, int columns, int row, int column) {
    if (rows == 1 && columns == 1) return base;
    if (rows == 1 || columns == 1) return base + "[" + std::to_string(row + column) + "]";
    return base + "[" + std::to_string(row) + ", " + std::to_string(column) + "]";
}

std::set<std::string> namesGiven(const std::vector<Json>& calls) {
    std::vector<std::string> made, used;
    for (const Json& c : calls) namesOf(c, &made, &used);
    return {made.begin(), made.end()};
}

}  // namespace

std::string setPanels(std::string_view figureFile, int rows, int columns, std::string* error) {
    const support::CLocale cLocale;
    const auto d = open(figureFile, error);
    if (!d) return std::string();
    if (rows < 1 || columns < 1) return *error = "a figure has a row and a column of panels at least", std::string();
    const Json* call = d->calls.empty() ? nullptr : &d->calls[0];
    const Json* as = call ? call->find("as") : nullptr;
    const Json *args = call ? call->find("args") : nullptr, *kwargs = call ? call->find("kwargs") : nullptr;
    int was[2] = {1, 1};
    bool known = as && as->isArray() && as->size() == 2 && call->find("call")->asString() == "subplots" && !call->find("on") && (!args || args->size() <= 2) && !(kwargs && kwargs->find("squeeze"));
    for (std::size_t i = 0; i < 2 && known; ++i) {
        const Json* n = args && i < args->size() ? &(*args)[i] : kwargs ? kwargs->find(i ? "ncols" : "nrows") : nullptr;
        if (n) known = n->isNumber() && n->asNumber() >= 1 && n->asNumber() <= 1000;
        if (n && known) was[i] = int(n->asNumber());
    }
    if (!known) return *error = "the panels of this figure were not made by subplots", std::string();
    const std::string old = (*as)[1].asString();
    std::string base = old;
    const bool one = rows == 1 && columns == 1, wasOne = was[0] == 1 && was[1] == 1;
    if (one != wasOne) {  // ax or axs, as matplotlib's own examples say
        const auto taken = namesGiven(d->calls);
        const std::string wanted = one ? "ax" : "axs";
        if (old == (one ? "axs" : "ax") && !taken.count(wanted)) base = wanted;
    }
    std::string gone;
    const Renamed renamed = [&](const std::string& name) {
        if (model::rootName(name) != old) return name;
        for (int r = 0; r < was[0]; ++r)
            for (int c = 0; c < was[1]; ++c) {
                const std::string panel = panelName(old, was[0], was[1], r, c);
                if (name.compare(0, panel.size(), panel) != 0 || (name.size() > panel.size() && name[panel.size()] != '.')) continue;
                if (r < rows && c < columns) return panelName(base, rows, columns, r, c) + name.substr(panel.size());
                gone = "the panel of row " + std::to_string(r + 1) + " and column " + std::to_string(c + 1) + " has something in it";
                return name;
            }
        gone = name + " names more than one panel";
        return name;
    };
    std::vector<Json> calls;
    for (const Json& c : d->calls) calls.push_back(callWithNames(c, renamed));
    if (!gone.empty()) return *error = gone, std::string();
    std::optional<Json> keywords;
    if (kwargs) {
        std::vector<std::pair<std::string, Json>> kept;
        for (const auto& [key, v] : kwargs->members())
            if (key != "nrows" && key != "ncols" && !(key == "height_ratios" && rows != was[0]) && !(key == "width_ratios" && columns != was[1])) kept.emplace_back(key, v);
        if (!kept.empty()) keywords = Json::object(std::move(kept));
    }
    calls[0] = Json::object({{"call", Json::string("subplots")}, {"as", Json::array({(*as)[0], Json::string(base)})}});
    std::vector<std::pair<std::string, Json>> members = calls[0].members();
    if (!one) members.emplace_back("args", Json::array({Json::integer(rows), Json::integer(columns)}));
    if (keywords) members.emplace_back("kwargs", *keywords);
    calls[0] = Json::object(std::move(members));
    return close(*d, calls, error);
}

std::string setName(std::string_view figureFile, std::size_t call, const std::string& name, std::string* error) {
    const support::CLocale cLocale;
    const auto d = openAt(figureFile, call, error);
    if (!d) return std::string();
    if (namesGiven(d->calls).count(name)) return *error = "the figure already has something named " + name, std::string();
    auto calls = d->calls;
    calls[call] = withMember(calls[call], "as", Json::string(name));
    return close(*d, calls, error);
}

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
    return withoutReferences(figureFile, toTable(table), error);
}

std::string tableValues(std::string_view reference, const std::vector<Table>& tables, std::string* error) {
    const support::CLocale cLocale;
    error->clear();
    auto value = parseValue(std::string(reference), error);
    if (!value) return std::string();
    if (!model::isTableReference(*value) && !model::isFit(*value)) return *error = "the value refers to no table", std::string();
    if (!model::isValue(*value, error) || !model::resolveTables(&*value, tables, error)) return std::string();
    return support::toJsonText(*value);
}

std::optional<PolynomialFit> fitOf(std::string_view reference, const std::vector<Table>& tables, std::string* error) {
    const support::CLocale cLocale;
    error->clear();
    const auto value = parseValue(std::string(reference), error);
    if (!value) return std::nullopt;
    if (!model::isFit(*value)) return *error = "the value is no fit", std::nullopt;
    if (!model::isValue(*value, error)) return std::nullopt;
    return model::fitOf(*value, tables, error);
}

std::string withTableValues(std::string_view figureFile, const std::vector<Table>& tables, std::string* error) {
    const support::CLocale cLocale;
    error->clear();
    auto d = open(figureFile, error);
    bool any = false;
    if (!d || !model::resolveTables(&d->calls, tables, &any, error)) return std::string();
    return any ? close(*d, d->calls, error) : std::string(figureFile);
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
        if (key == "table" || key == "axis") return text;
        if (model::namesAColumn(key)) return text == column ? name : text;
        return tables::withColumnRenamed(text, table, column, name);
    };
    return withChanged(figureFile, toColumn(table, column), change, error);
}

std::string removeColumn(std::string_view figureFile, const Table& table, const std::string& column, std::string* error) {
    const support::CLocale cLocale;
    return withoutReferences(figureFile, toColumn(table, column), error);
}

std::vector<std::string> figureSubsets(std::string_view figureFile, const Table& table, std::string* error) {
    const support::CLocale cLocale;
    std::vector<std::string> subsets;
    const auto d = open(figureFile, error);
    if (!d) return subsets;
    error->clear();
    for (const Json& call : d->calls)
        visitReferences(call, [&](const Json& r) {
            if (textIn(r, "table") != table.name) return;
            for (const std::string& name : subsetsOf(r, table)) addOnce(name, &subsets);
        });
    return subsets;
}

std::string renameSubset(std::string_view figureFile, const Table& table, const std::string& subset, const std::string& name, std::string* error) {
    const support::CLocale cLocale;
    const Change change = [&](const std::string& key, const std::string& text) {
        return key == "expression" || key == "subset" ? tables::withSubsetRenamed(text, table, subset, name) : text;
    };
    return withChanged(figureFile, toSubset(table, subset), change, error);
}

std::string removeSubset(std::string_view figureFile, const Table& table, const std::string& subset, std::string* error) {
    const support::CLocale cLocale;
    return withoutReferences(figureFile, toSubset(table, subset), error);
}

std::vector<std::pair<std::string, std::string>> rcDefaults() {
    const support::CLocale cLocale;
    std::vector<std::pair<std::string, std::string>> out;
    const rc::Params params = rc::Params::defaults();
    const auto among = [](const std::vector<std::string>& keys, const std::string& key) { return std::binary_search(keys.begin(), keys.end(), key); };
    for (const std::string& key : params.keys())
        if (key[0] != '_' && !among(rc::Params::inertKeys(), key) && !among(rc::Params::unsupportedKeys(), key)) out.emplace_back(key, support::toJsonText(params.value(key)));
    return out;
}

std::vector<std::pair<std::string, std::string>> figureRc(std::string_view figureFile, std::string* error) {
    const support::CLocale cLocale;
    std::vector<std::pair<std::string, std::string>> out;
    const auto d = open(figureFile, error);
    if (!d) return out;
    error->clear();
    if (const Json* rc = d->root.find("rc"))
        for (const auto& [key, value] : rc->members()) out.emplace_back(key, support::toJsonText(value));
    return out;
}

std::string setRc(std::string_view figureFile, const std::string& key, const std::string& value, std::string* error) {
    const support::CLocale cLocale;
    const auto d = open(figureFile, error);
    if (!d) return std::string();
    std::vector<std::pair<std::string, Json>> settings;
    if (const Json* rc = d->root.find("rc")) settings = rc->members();
    const auto at = std::find_if(settings.begin(), settings.end(), [&](const auto& s) { return s.first == key; });
    if (value.empty()) {
        if (at != settings.end()) settings.erase(at);
    } else {
        const auto v = parseValue(value, error);
        if (!v) return std::string();
        rc::Params probe = rc::Params::defaults();
        std::string why;
        if (!probe.set(key, *v, &why)) return *error = key + ": " + why, std::string();
        if (at != settings.end()) at->second = *v;
        else settings.emplace_back(key, *v);
    }
    // after the version and the style, before the calls
    std::vector<std::pair<std::string, Json>> members;
    for (const auto& m : d->root.members()) {
        if (m.first == "rc") continue;
        if (m.first == "calls" && !settings.empty()) members.emplace_back("rc", Json::object(settings));
        members.push_back(m);
    }
    Document changed;
    changed.root = Json::object(std::move(members));
    return close(changed, d->calls, error);
}

std::vector<std::string> styleNames() {
    const support::CLocale cLocale;
    return rc::styleNames();
}

std::vector<std::string> colormapNames() { return colors::Colormap::names(); }

std::vector<std::uint32_t> colormapColours(const std::string& name, int count) {
    const support::CLocale cLocale;
    std::vector<std::uint32_t> out;
    const auto map = colors::Colormap::named(name);
    for (int i = 0; map && i < count; ++i) {
        const auto& c = map->lut()[std::size_t(double(i) / std::max(count - 1, 1) * double(map->size() - 1) + 0.5)];
        std::uint32_t argb = 0;
        for (const std::size_t part : {3, 0, 1, 2}) argb = argb << 8 | std::uint32_t(c[part] * 255 + 0.5);
        out.push_back(argb);
    }
    return out;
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
