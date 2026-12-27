#include "model/figure_model.hpp"

#include "model/time_values.hpp"
#include "support/base64.hpp"
#include "support/fstring.hpp"
#include "support/pylambda.hpp"

#include "axes/dates.hpp"

#include "support/pyformat.hpp"
#include "svg/svg_renderer.h"
#include "tables/fit.hpp"

#include <algorithm>
#include <cctype>
#include <functional>
#include <set>

namespace calculate_plot::model {

using support::Json;

namespace {

bool isIdentifier(const std::string& s) {
    if (s.empty() || !(std::isalpha(static_cast<unsigned char>(s[0])) || s[0] == '_')) return false;
    for (char c : s)
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '_')) return false;
    if (support::isPythonKeyword(s)) return false;  // (the exported script could not hold it)
    return s.rfind("__", 0) != 0;  // no dunder names: nothing but plain plotting calls
}

// "ax", "axs[1]", "axs[0, 1]", "gs[1:, :2]", "axd['A']", "ax.xaxis", "axs[1].yaxis": a name, optionally indexed by
// integers and slices or by a string key in quotes (no quotes or backslashes in it), then optionally attributes of it.
bool isObjectReference(const std::string& s, std::string& name) {
    const auto end = s.find_first_of("[.");
    name = s.substr(0, end);
    if (!isIdentifier(name)) return false;
    std::size_t at = end;
    if (at != std::string::npos && s[at] == '[') {
        std::size_t close = std::string::npos;
        if (at + 1 < s.size() && (s[at + 1] == '\'' || s[at + 1] == '"')) {
            const char quote = s[at + 1];
            const auto last = s.find(quote, at + 2);
            if (last == std::string::npos || last + 1 >= s.size() || s[last + 1] != ']') return false;
            for (char c : s.substr(at + 2, last - at - 2))
                if (c == '\'' || c == '"' || c == '\\' || c == '\n') return false;
            close = last + 1;
        } else {
            close = s.find(']', at);
            if (close == std::string::npos) return false;
            for (char c : s.substr(at + 1, close - at - 1))
                if (!(std::isdigit(static_cast<unsigned char>(c)) || c == ',' || c == ' ' || c == '-' || c == ':')) return false;
        }
        at = close + 1 == s.size() ? std::string::npos : close + 1;
    }
    while (at != std::string::npos) {
        if (s[at] == '[' && at >= 7 && s.compare(at - 7, 7, ".spines") == 0) {
            // ax.spines['top'], ax.spines[['top', 'right']], ax.spines[:]
            const bool several = s.compare(at, 2, "[[") == 0;
            const auto close = s.find(several ? "]]" : "]", at);
            if (close == std::string::npos) return false;
            const std::string inside = s.substr(at + (several ? 2 : 1), close - at - (several ? 2 : 1));
            if (inside.empty() || inside.find_first_not_of("abcdefghijklmnopqrstuvwxyz'\", ") != std::string::npos) {
                if (inside != ":" || several) return false;
            } else {
                char open = 0;  // each name in its quotes, a comma between two
                bool comma = true;
                for (const char c : inside) {
                    if (open) open = c == open ? 0 : c == ',' || c == ' ' || c == '\'' || c == '"' ? '!' : open;
                    else if (c == ',' && several && !comma) comma = true;
                    else if ((c == '\'' || c == '"') && comma) open = c, comma = false;
                    else if (c != ' ') return false;
                    if (open == '!') return false;
                }
                if (open || comma) return false;
            }
            at = close + (several ? 2 : 1);
            if (at == s.size()) at = std::string::npos;
            continue;
        }
        if (s[at] == '[' && at >= 5 && s.compare(at - 5, 5, ".axis") == 0) {
            // ax.axis['left'], ax.axis['left', 'top'], ax.axis[:] of axisartist
            const auto close = s.find(']', at);
            if (close == std::string::npos) return false;
            const std::string inside = s.substr(at + 1, close - at - 1);
            if (inside != ":") {
                char open = 0;  // each name in its quotes, a comma between two
                bool comma = true, any = false;
                for (const char c : inside) {
                    if (open && c == open) open = 0;
                    else if (open && !(std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '=' || c == ' ' || c == '-' || c == '.')) return false;
                    else if (open) continue;
                    else if (c == ',' && any && !comma) comma = true;
                    else if ((c == '\'' || c == '"') && comma) open = c, comma = false, any = true;
                    else if (c != ' ') return false;
                }
                if (open || comma) return false;
            }
            at = close + 1 == s.size() ? std::string::npos : close + 1;
            continue;
        }
        if (s[at] == '[') {  // an element of a list an attribute gives: ax.lines[0], ax.texts[-1]
            const auto close = s.find(']', at);
            if (close == std::string::npos) return false;
            const std::string index = s.substr(at + 1, close - at - 1);
            const std::size_t sign = index.empty() || index[0] != '-' ? 0 : 1;
            if (index.size() == sign || index.size() > sign + 9 || index.find_first_not_of("0123456789", sign) != std::string::npos) return false;
            at = close + 1 == s.size() ? std::string::npos : close + 1;
            continue;
        }
        if (s[at] != '.') return false;
        const auto next = s.find_first_of(".[", at + 1);
        if (!isIdentifier(s.substr(at + 1, next == std::string::npos ? std::string::npos : next - at - 1))) return false;
        at = next;
    }
    return true;
}

}  // namespace

const std::set<std::string>& namedFunctions() {
    static const std::set<std::string> names = {"np.mean", "np.sum", "np.max", "np.min", "np.median", "len",
                                                "mlab.window_hanning", "mlab.window_none", "mlab.detrend_none",
                                                "mlab.detrend_mean", "mlab.detrend_linear"};
    return names;
}

namespace {

// The classes that axes_class may name: {"$ref": "axisartist.Axes"}
const std::set<std::string>& axesClasses() {
    static const std::set<std::string> names = {"axisartist.Axes", "axisartist.Subplot", "axisartist.AxesZero", "axisartist.SubplotZero", "axisartist.HostAxes", "floating_axes.FloatingAxes", "floating_axes.FloatingSubplot"};
    return names;
}

bool mentionsAxesClass(const Json& v, const std::string& module) {
    if (v.isArray()) return std::any_of(v.items().begin(), v.items().end(), [&](const Json& one) { return mentionsAxesClass(one, module); });
    if (!v.isObject()) return false;
    return std::any_of(v.members().begin(), v.members().end(), [&](const auto& m) {
        return (m.first == "$ref" && m.second.isString() && axesClasses().count(m.second.asString()) && m.second.asString().compare(0, module.size() + 1, module + ".") == 0) || mentionsAxesClass(m.second, module);
    });
}

// `known`: the names earlier calls gave their results, which {"$ref": name} may use
bool validValue(const Json& v, const std::set<std::string>& known, std::string* error) {
    if (v.isArray()) {
        for (const Json& item : v.items())
            if (!validValue(item, known, error)) return false;
        return true;
    }
    if (v.isObject()) {
        if (v.members().empty()) {
            if (error) *error = "an object value must be {\"$tuple\": [...]}, {\"$dict\": {...}}, {\"$float\": ...}, {\"$new\": ...} or {\"$ref\": ...}, not {}";
            return false;
        }
        if (v.members().size() == 1 && v.members()[0].first == "$float") {
            const Json& f = v.members()[0].second;
            if (f.isString() && (f.asString() == "nan" || f.asString() == "inf" || f.asString() == "-inf")) return true;
            if (error) *error = "{\"$float\": ...} must be \"nan\", \"inf\" or \"-inf\"";
            return false;
        }
        if (v.members()[0].first == "$array") {
            // {"$array": {"dtype": name, "data": nested lists}}: np.array(data, dtype=np.<name>)
            const Json& a = v.members()[0].second;
            static const std::set<std::string> dtypes = {"bool", "uint8", "int16", "uint16", "int32", "int64", "float32", "float64"};
            const Json* dtype = a.isObject() ? a.find("dtype") : nullptr;
            const Json* data = a.isObject() ? a.find("data") : nullptr;
            if (v.members().size() == 1 && a.members().size() == 2 && dtype && dtype->isString() && units::isTimeType(dtype->asString()) && data && data->isArray())
                return units::validTimeArray(dtype->asString(), *data, error);
            if (v.members().size() != 1 || !dtype || !data || a.members().size() != 2 || !dtype->isString() ||
                !dtypes.count(dtype->asString()) || !data->isArray()) {
                if (error)
                    *error = "{\"$array\": ...} must be {\"dtype\": one of bool, uint8, int16, uint16, int32, int64, "
                             "float32, float64, datetime64[unit], timedelta64[unit], \"data\": [...]}";
                return false;
            }
            return validValue(*data, known, error);
        }
        if (v.members()[0].first == "$column" || v.members()[0].first == "$expr") {
            // a table's column, or an expression over its columns (resolveTables)
            const std::string kind = v.members()[0].first, what = kind == "$column" ? "column" : "expression";
            const Json& r = v.members()[0].second;
            bool valid = v.members().size() == 1 && r.isObject() && r.find("table") && r.find(what);
            for (const auto& [key, value] : r.members()) valid = valid && value.isString() && (key == "table" || key == what || key == "subset");
            if (!valid && error)
                *error = "{\"" + kind + "\": ...} must be {\"table\": name, \"" + what + "\": " + (what == "column" ? "name" : "text") +
                         "}, perhaps with \"subset\": a condition";
            return valid;
        }
        if (v.members()[0].first == "$grid") {  // rows that are the cells of a grid (resolveTables)
            const Json& r = v.members()[0].second;
            const Json *axis = r.isObject() ? r.find("axis") : nullptr, *z = r.isObject() ? r.find("z") : nullptr, *mesh = r.isObject() ? r.find("mesh") : nullptr;
            bool valid = v.members().size() == 1 && r.isObject() && r.find("table") && r.find("x") && r.find("y") && (axis ? 1 : 0) + (z ? 1 : 0) + (mesh ? 1 : 0) == 1;
            for (const auto& [key, value] : r.members()) valid = valid && value.isString() && (key == "table" || key == "axis" || key == "mesh" || key == "subset" || (key != "column" && namesAColumn(key)));
            for (const Json* along : {axis, mesh}) valid = valid && (!along || along->asString() == "x" || along->asString() == "y");
            if (!valid && error)
                *error = "{\"$grid\": ...} must be {\"table\": name, \"x\": name, \"y\": name} with \"z\": name or \"axis\" or \"mesh\": \"x\" or \"y\", perhaps with \"subset\": a condition";
            return valid;
        }
        if (v.members()[0].first == "$fit") {  // the polynomial that is fitted to points (resolveTables)
            const Json& r = v.members()[0].second;
            const Json *x = r.isObject() ? r.find("x") : nullptr, *y = r.isObject() ? r.find("y") : nullptr;
            const Json *degree = r.isObject() ? r.find("degree") : nullptr, *axis = r.isObject() ? r.find("axis") : nullptr;
            const bool valid = v.members().size() == 1 && r.isObject() && r.members().size() == 4 && x && y && degree && degree->isNumber() && degree->isInteger() &&
                               degree->asNumber() >= 0 && degree->asNumber() <= tables::kHighestDegree && axis && axis->isString() && (axis->asString() == "x" || axis->asString() == "y");
            if (!valid && error)
                *error = "{\"$fit\": ...} must be {\"x\": the points' x, \"y\": their y, \"degree\": 0 to " + std::to_string(tables::kHighestDegree) + ", \"axis\": \"x\" or \"y\"}, and nothing else";
            return valid && validValue(*x, known, error) && validValue(*y, known, error);
        }
        if (v.members()[0].first == "$bytes") {
            // {"$bytes": base64}: a file kept in the figure file, as plt.imread takes it (io.BytesIO)
            const Json& text = v.members()[0].second;
            if (v.members().size() == 1 && text.isString() && support::decodeBase64(text.asString())) return true;
            if (error) *error = "{\"$bytes\": ...} must be base64 text, and nothing else";
            return false;
        }
        if (v.members()[0].first == "$new") {
            const Json& cls = v.members()[0].second;
            if (v.members().size() == 1 && cls.isString() && isIdentifier(cls.asString())) return true;
            if (error) *error = "{\"$new\": ...} must name a class pyplot holds, and nothing else";
            return false;
        }
        if (v.members()[0].first == "$ref") {
            const Json& name = v.members()[0].second;
            std::string base;
            if (v.members().size() == 1 && name.isString() && isObjectReference(name.asString(), base) && known.count(base))
                return true;
            if (v.members().size() == 1 && name.isString() && axesClasses().count(name.asString())) return true;
            if (error) *error = "{\"$ref\": ...} must name the result of an earlier call (or an element of it), and nothing else";
            return false;
        }
        if (v.members()[0].first == "$datetime") {
            const Json& d = v.members()[0].second;
            axes::dates::DateTime dt;
            if (v.members().size() == 1 && d.isString() && axes::dates::parseIso(d.asString(), &dt)) return true;
            if (error) *error = "{\"$datetime\": ...} must be a date and time as YYYY-MM-DDTHH:MM:SS (a year from 1 to 9999)";
            return false;
        }
        if (v.members()[0].first == "$timedelta") {
            if (v.members().size() == 1 && units::timedelta(v)) return true;
            if (error) *error = "{\"$timedelta\": ...} must be [days, seconds, microseconds], whole numbers";
            return false;
        }
        if (v.members()[0].first == "$slice") {
            // {"$slice": [start, stop, step]}: slice(start, stop, step), each a whole number or null
            const Json& parts = v.members()[0].second;
            bool valid = v.members().size() == 1 && parts.isArray() && parts.size() > 0 && parts.size() < 4;
            for (const Json& part : valid ? parts.items() : std::vector<Json>{})
                valid = valid && (part.isNull() || (part.isNumber() && part.isInteger() && part.asNumber() > -1e15 && part.asNumber() < 1e15));
            if (!valid && error) *error = "{\"$slice\": ...} must be one to three whole numbers or nulls, and nothing else";
            return valid;
        }
        if (v.members()[0].first == "$func") {
            // {"$func": name}: a function by its name, among those figure files may pass (a reduction for hexbin)
            const Json& name = v.members()[0].second;
            if (v.members().size() == 1 && name.isString() && namedFunctions().count(name.asString())) return true;
            if (error)
                *error = "{\"$func\": ...} must be one of np.mean, np.sum, np.max, np.min, np.median, len, mlab.window_hanning, "
                         "mlab.window_none, mlab.detrend_none, mlab.detrend_mean, mlab.detrend_linear";
            return false;
        }
        if (v.members()[0].first == "$lambda") {
            const Json& body = v.members()[0].second;
            std::string why = "it must be text";
            if (v.members().size() == 1 && body.isArray()) {  // ["x", "y - x"]: lambda x, y: (x, y - x)
                bool valid = body.size() == 2;
                for (const Json& part : body.items()) valid = valid && part.isString() && support::PyLambda::parse(part.asString(), &why, true);
                if (valid) return true;
                if (error) *error = "{\"$lambda\": [...]} must hold the two values of a function of x and y (" + why + ")";
                return false;
            }
            if (v.members().size() == 1 && body.isString() && support::PyLambda::parse(body.asString(), &why)) return true;
            if (error) *error = "{\"$lambda\": ...} must be the body of a function of x (" + why + ")";
            return false;
        }
        if (v.members()[0].first == "$format") {
            // {"$format": text}: the label of a tick, lambda x, pos: f'<text>'
            const Json& text = v.members()[0].second;
            std::string why = "it must be text";
            if (v.members().size() == 1 && text.isString() && support::FormatLambda::parse(text.asString(), &why)) return true;
            if (error) *error = "{\"$format\": ...} must be the text of a tick, its fields functions of x, or pos (" + why + ")";
            return false;
        }
        if (v.members()[0].first == "$add") {
            // {"$add": [a, b, ...]}: a + b + ..., each the name of a transform or such a sum
            const Json& parts = v.members()[0].second;
            bool valid = v.members().size() == 1 && parts.isArray() && parts.size() > 1;
            for (const Json& part : valid ? parts.items() : std::vector<Json>{})
                valid = valid && part.isObject() && part.members().size() == 1 && (part.members()[0].first == "$ref" || part.members()[0].first == "$add");
            if (!valid) {
                if (error) *error = "{\"$add\": ...} must be a list of two or more transforms ({\"$ref\": name}, or a sum of them), and nothing else";
                return false;
            }
            return validValue(parts, known, error);
        }
        if (v.members()[0].first == "$cycler") {
            // {"$cycler": {property: [values], ...}}: cycler(property=[values], ...), lists of one length
            const Json& c = v.members()[0].second;
            bool valid = v.members().size() == 1 && c.isObject() && !c.members().empty();
            for (const auto& [property, values] : c.members())
                valid = valid && isIdentifier(property) && values.isArray() && values.size() > 0 && values.size() == c.members()[0].second.size();
            if (!valid) {
                if (error) *error = "{\"$cycler\": ...} must be {property: [values], ...}, the lists of one length, and nothing else";
                return false;
            }
            for (const auto& member : c.members())
                if (!validValue(member.second, known, error)) return false;
            return true;
        }
        if (v.members()[0].first == "$dict") {
            const Json& d = v.members()[0].second;
            if (v.members().size() == 1 && d.isArray()) {  // [[0, "zero"], ...]: a dict whose keys are numbers
                for (const Json& pair : d.items()) {
                    if (!pair.isArray() || pair.size() != 2 || !pair[0].isNumber()) {
                        if (error) *error = "{\"$dict\": [...]} must hold pairs of a number and a value";
                        return false;
                    }
                    if (!validValue(pair[1], known, error)) return false;
                }
                return true;
            }
            if (v.members().size() != 1 || !d.isObject()) {
                if (error) *error = "{\"$dict\": ...} must hold one JSON object, and nothing else";
                return false;
            }
            for (const auto& member : d.members())
                if (!validValue(member.second, known, error)) return false;
            return true;
        }
        if (v.members().size() != 1 || v.members()[0].first != "$tuple" || !v.members()[0].second.isArray()) {
            if (error)
                *error = "an object value must be {\"$tuple\": [...]}, {\"$dict\": {...}}, {\"$float\": ...}, {\"$new\": ...}, {\"$ref\": ...}, {\"$datetime\": ...}, {\"$timedelta\": ...}, {\"$lambda\": ...}, {\"$format\": ...}, {\"$cycler\": ...}, {\"$slice\": ...} or {\"$func\": ...}, not " +
                         (v.members().empty() ? std::string("{}") : v.members()[0].first);
            return false;
        }
        return validValue(v.members()[0].second, known, error);
    }
    return true;
}

std::string python(const Json& v) {
    switch (v.type()) {
    case Json::Type::Null: return "None";
    case Json::Type::Bool: return v.asBool() ? "True" : "False";
    case Json::Type::Number: {
        const std::string& t = v.numberText();
        if (t.find_first_of(".eE") == std::string::npos) return t;  // a Python int
        return support::pythonRepr(v.asNumber());
    }
    case Json::Type::String: return svg::pythonStrRepr(v.asString());
    case Json::Type::Array: {
        std::string out = "[";
        for (std::size_t i = 0; i < v.size(); ++i) out += (i ? ", " : "") + python(v[i]);
        return out + "]";
    }
    case Json::Type::Object: {
        if (v.members()[0].first == "$float") return "float('" + v.members()[0].second.asString() + "')";
        if (v.members()[0].first == "$bytes") return "BytesIO(b64decode('" + v.members()[0].second.asString() + "'))";
        if (v.members()[0].first == "$new") return "plt." + v.members()[0].second.asString() + "()";
        if (v.members()[0].first == "$array") {
            const Json& a = v.members()[0].second;
            if (units::isTimeType(a.find("dtype")->asString())) return "np.array(" + python(*a.find("data")) + ", dtype='" + a.find("dtype")->asString() + "')";
            return "np.array(" + python(*a.find("data")) + ", dtype=np." + a.find("dtype")->asString() + ")";
        }
        if (v.members()[0].first == "$ref") return v.members()[0].second.asString();
        if (v.members()[0].first == "$add") {
            std::string out;
            for (const Json& part : v.members()[0].second.items()) {
                const bool sum = part.members()[0].first == "$add";
                out += (out.empty() ? "" : " + ") + (sum ? "(" + python(part) + ")" : python(part));
            }
            return out;
        }
        if (v.members()[0].first == "$lambda" && v.members()[0].second.isArray())
            return "lambda x, y: (" + v.members()[0].second[0].asString() + ", " + v.members()[0].second[1].asString() + ")";
        if (v.members()[0].first == "$lambda") return "lambda x: " + v.members()[0].second.asString();
        if (v.members()[0].first == "$func") return v.members()[0].second.asString();
        if (v.members()[0].first == "$slice") {
            std::string out;
            for (const Json& part : v.members()[0].second.items()) out += (out.empty() ? "" : ", ") + python(part);
            return "slice(" + out + ")";
        }
        if (v.members()[0].first == "$format") return "lambda x, pos: f" + svg::pythonStrRepr(v.members()[0].second.asString());
        if (v.members()[0].first == "$datetime") {  // repr(datetime.datetime): the seconds only when not 0
            axes::dates::DateTime dt;
            axes::dates::parseIso(v.members()[0].second.asString(), &dt);
            std::string out = "datetime.datetime(" + std::to_string(dt.year) + ", " + std::to_string(dt.month) + ", " +
                              std::to_string(dt.day) + ", " + std::to_string(dt.hour) + ", " + std::to_string(dt.minute);
            if (dt.second || dt.microsecond) out += ", " + std::to_string(dt.second);
            if (dt.microsecond) out += ", " + std::to_string(dt.microsecond);
            return out + ")";
        }
        if (v.members()[0].first == "$timedelta") {  // repr(datetime.timedelta)
            static const char* const names[] = {"days", "seconds", "microseconds"};
            std::string out;
            for (std::size_t i = 0; i < 3; ++i)
                if (const Json& part = v.members()[0].second[i]; part.asNumber() != 0) out += (out.empty() ? "" : ", ") + std::string(names[i]) + "=" + python(part);
            return "datetime.timedelta(" + (out.empty() ? "0" : out) + ")";
        }
        if (v.members()[0].first == "$cycler") {
            std::string out = "cycler(";
            for (const auto& [property, values] : v.members()[0].second.members())
                out += (out.back() == '(' ? "" : ", ") + property + "=" + python(values);
            return out + ")";
        }
        if (v.members()[0].first == "$dict") {
            std::string out = "{";
            bool first = true;
            if (v.members()[0].second.isArray()) {
                for (const Json& pair : v.members()[0].second.items()) out += (out.size() > 1 ? ", " : "") + python(pair[0]) + ": " + python(pair[1]);
                return out + "}";
            }
            for (const auto& [key, value] : v.members()[0].second.members()) {
                out += (first ? "" : ", ") + svg::pythonStrRepr(key) + ": " + python(value);
                first = false;
            }
            return out + "}";
        }
        const Json& items = v.members()[0].second;
        std::string out = "(";
        for (std::size_t i = 0; i < items.size(); ++i) out += (i ? ", " : "") + python(items[i]);
        return out + (items.size() == 1 ? ",)" : ")");
    }
    }
    return "None";
}

}  // namespace

std::string pythonOf(const Json& value) { return python(value); }

bool isValue(const Json& value, std::string* error) { return validValue(value, {}, error); }

std::string rootName(const std::string& on) { return on.substr(0, on.find_first_of("[.")); }

void namesIn(const Json& value, std::vector<std::string>* names) {
    if (value.isObject()) {
        if (const Json* r = value.find("$ref"); r && r->isString() && value.members().size() == 1) names->push_back(rootName(r->asString()));
        for (const auto& m : value.members()) namesIn(m.second, names);
    } else if (value.isArray()) {
        for (const Json& x : value.items()) namesIn(x, names);
    }
}

namespace {

// Without the hidden calls, and without those that use an object they would make; `gone`: the names of these objects
void dropHidden(std::vector<Call>* calls, std::set<std::string>* gone) {
    std::vector<Call> kept;
    for (Call& call : *calls) {
        std::vector<std::string> used;
        if (!gone->empty()) {  // (large data are not looked through for nothing)
            used.push_back(rootName(call.on));
            for (const Json& a : call.args) namesIn(a, &used);
            for (const auto& k : call.kwargs) namesIn(k.second, &used);
        }
        const bool goes = call.hidden || std::any_of(used.begin(), used.end(), [&](const std::string& n) { return gone->count(n) > 0; });
        for (const std::string& name : call.as) goes ? void(gone->insert(name)) : void(gone->erase(name));  // (a name may be given again)
        if (goes) continue;
        dropHidden(&call.calls, gone);
        kept.push_back(std::move(call));
    }
    *calls = std::move(kept);
}

}  // namespace

const std::set<std::string>& callModules() {
    static const std::set<std::string> all = {"mpl", "colors", "mtri", "mpatches", "mpath", "mcoll", "mlines", "mtext", "mticker", "mdates", "mtransforms", "offsetbox", "patheffects", "sankey", "art3d", "axes_grid1", "axes_divider", "axes_size", "inset_locator", "anchored_artists", "parasite_axes", "axes_rgb", "grid_finder", "angle_helper", "grid_helper_curvelinear", "floating_axes", "PolarAxes"};
    return all;
}

std::optional<Figure> parseFigure(std::string_view json, std::string* error) {
    support::JsonError jsonError;
    const auto doc = support::parseJson(json, &jsonError);
    auto fail = [&](const std::string& message) -> std::optional<Figure> {
        if (error) *error = message;
        return std::nullopt;
    };
    if (!doc) return fail("not valid JSON: " + jsonError.message);
    if (!doc->isObject()) return fail("a figure file is a JSON object");
    const Json* version = doc->find("version");
    if (!version || !version->isNumber() || version->asNumber() != 1) return fail("unsupported figure file version");
    Figure figure;
    if (const Json* style = doc->find("style")) {
        bool names = style->isString() || style->isArray();
        if (style->isArray())
            for (const Json& name : style->items()) names = names && name.isString();
        if (!names) return fail("\"style\" must be a style name or a list of style names");
        figure.style = *style;
    }
    if (const Json* rc = doc->find("rc")) {
        if (!rc->isObject()) return fail("\"rc\" must be an object");
        for (const auto& [key, value] : rc->members()) {
            std::string valueError;
            if (!validValue(value, {}, &valueError)) return fail("rc " + key + ": " + valueError);
            figure.rc.emplace_back(key, value);
        }
    }
    const Json* calls = doc->find("calls");
    if (!calls || !calls->isArray()) return fail("\"calls\" must be a list");
    // the modules the script imports: calls may be on "colors" (matplotlib.colors), "mtri" (matplotlib.tri),
    // "mpatches" (matplotlib.patches), "mpath" and "mpath.Path" (matplotlib.path), "mcoll"
    // (matplotlib.collections), "mlines" (matplotlib.lines), "mtext" (matplotlib.text), "mticker" (matplotlib.ticker), and no result takes their names
    static const std::set<std::string> modules = {"plt", "mpl", "np", "colors", "mtri", "mpatches", "mpath", "mcoll", "mlines", "mtext", "mticker", "mdates", "mtransforms", "offsetbox", "patheffects", "sankey", "art3d", "axes_grid1", "axes_divider", "axes_size", "inset_locator", "anchored_artists", "parasite_axes", "axes_rgb", "grid_finder", "angle_helper", "grid_helper_curvelinear", "floating_axes", "PolarAxes", "mlab", "locale", "datetime", "cycler", "BytesIO", "b64decode"};
    std::set<std::string> known = callModules();
    std::string why;
    const std::function<bool(const Json&, std::vector<Call>*)> read = [&](const Json& list, std::vector<Call>* out) {
        const auto refuse = [&](const std::string& message) { return why = message, false; };
        for (const Json& c : list.items()) {
            if (!c.isObject()) return refuse("each call is an object");
            Call call;
            const Json* method = c.find("call");
            const bool special = method && method->isString() && (method->asString() == "__call__" || method->asString() == "__getitem__" || method->asString() == "__setitem__");  // x(...), x[key] and x[key] = value
            if (!method || !method->isString() || !(special || isIdentifier(method->asString())))
                return refuse("a call needs a method name, a plain identifier: " +
                            (method && method->isString() ? method->asString() : std::string("(none)")));
            call.method = method->asString();
            if (const Json* on = c.find("on")) {
                std::string name;
                if (!on->isString() || !isObjectReference(on->asString(), name))
                    return refuse("\"on\" must name an object, e.g. ax or axs[1]");
                if (!known.count(name) && on->asString() != "plt.rcParams" && on->asString() != "plt.style")
                    return refuse("unknown object " + on->asString() + " in a call to " + call.method);
                call.on = on->asString();
            }
            if (special && call.on.empty()) return refuse(call.method + " needs \"on\", the object");
            if (const Json* args = c.find("args")) {
                if (!args->isArray()) return refuse("\"args\" must be a list");
                for (const Json& a : args->items()) {
                    std::string valueError;
                    if (!validValue(a, known, &valueError)) return refuse(call.method + ": " + valueError);
                    call.args.push_back(a);
                }
            }
            if (const Json* kwargs = c.find("kwargs")) {
                if (!kwargs->isObject()) return refuse("\"kwargs\" must be an object");
                for (const auto& [key, value] : kwargs->members()) {
                    if (!isIdentifier(key)) return refuse("a keyword argument needs a plain name, not " + key);
                    std::string valueError;
                    if (!validValue(value, known, &valueError)) return refuse(call.method + " " + key + ": " + valueError);
                    call.kwargs.emplace_back(key, value);
                }
            }
            if (call.method == "__setitem__" && (call.args.size() != 2 || !call.kwargs.empty() || c.find("as") || c.find("calls"))) return refuse("__setitem__ takes a key and a value, and gives nothing to name");
            if (const Json* as = c.find("as")) {
                std::vector<std::string> names;
                if (as->isString()) names.push_back(as->asString());
                else if (as->isArray())
                    for (const Json& n : as->items()) names.push_back(n.isString() ? n.asString() : "");
                for (const auto& n : names) {
                    if (!isIdentifier(n)) return refuse("\"as\" needs plain names, not " + n);
                    if (modules.count(n)) return refuse("\"as\" cannot name " + n + ": the script imports a module by that name");
                    known.insert(n);
                }
                call.as = names;
            }
            if (call.method == "__getitem__" && (call.args.size() != 1 || !call.kwargs.empty())) return refuse("__getitem__ takes one key");
            const Json* block = c.find("calls");
            call.with = block && block->isArray();
            if (const Json* hidden = c.find("hidden")) {
                if (!hidden->isBool()) return refuse("\"hidden\" is true or false");
                call.hidden = hidden->asBool();
            }
            if (call.isBlock() != call.with)
                return refuse(call.isBlock() ? call.method + " needs \"calls\", the list of calls made in it"
                                             : "\"calls\" goes with rc_context, plt.style.context and xkcd only");
            if (block && !call.as.empty()) return refuse(call.method + " returns nothing to name");
            if (block && !read(*block, &call.calls)) return false;
            call.number = out->size();
            out->push_back(std::move(call));
        }
        return true;
    };
    if (!read(*calls, &figure.calls)) return fail(why);
    std::set<std::string> gone;
    dropHidden(&figure.calls, &gone);
    return figure;
}

// Whether a value holds a {"$datetime": ...} anywhere; or a {"$lambda": ...} that uses NumPy
bool uses(const Json& v, bool datetime) {
    if (v.isArray()) {
        for (const Json& item : v.items())
            if (uses(item, datetime)) return true;
        return false;
    }
    if (!v.isObject()) return false;
    for (const auto& [key, value] : v.members()) {
        if (datetime && (key == "$datetime" || key == "$timedelta")) return true;
        if (!datetime && key == "$array") return true;
        if (!datetime && key == "$func" && value.isString() && value.asString().rfind("np.", 0) == 0) return true;
        if (!datetime && key == "$lambda" && value.isArray()) {
            std::string unused;
            for (const Json& part : value.items())
                if (const auto f = part.isString() ? support::PyLambda::parse(part.asString(), &unused, true) : std::nullopt; f && f->usesNumpy()) return true;
        }
        if (!datetime && key == "$lambda" && value.isString()) {
            std::string why;
            const auto f = support::PyLambda::parse(value.asString(), &why);
            if (f && f->usesNumpy()) return true;
        }
        if (!datetime && key == "$format" && value.isString()) {
            std::string why;
            const auto f = support::FormatLambda::parse(value.asString(), &why);
            if (f && f->usesNumpy()) return true;
        }
        if (uses(value, datetime)) return true;
    }
    return false;
}

// Whether a value holds an object of this key anywhere: {"$cycler": ...}, {"$bytes": ...}
bool holds(const Json& v, const char* key) {
    if (v.isArray()) return std::any_of(v.items().begin(), v.items().end(), [&](const Json& item) { return holds(item, key); });
    if (!v.isObject()) return false;
    return std::any_of(v.members().begin(), v.members().end(), [&](const auto& m) { return m.first == key || holds(m.second, key); });
}
bool usesCycler(const Json& v) { return holds(v, "$cycler"); }

std::string exportPython(const Figure& figure, std::string_view version, const tables::TableCode* tables) {
    std::set<std::string> gridModules;  // of mpl_toolkits.axisartist
    bool datetimes = false, numpy = false, colorsModule = false, triModule = false, patchesModule = false, pathModule = false, collectionsModule = false, linesModule = false, textModule = false, tickerModule = false, transformsModule = false, offsetboxModule = false, axesGridModule = false, axesDividerModule = false, insetModule = false, anchoredModule = false, parasiteModule = false, rgbModule = false, axisartistModule = false, polarModule = false, axesSizeModule = false, effectsModule = false, sankeyModule = false, mlabModule = false, art3dModule = false, mplModule = false, datesModule = false;
    // a function of matplotlib.mlab named anywhere in the calls ({"$func": "mlab...."})
    std::function<bool(const Json&)> mlabUsed = [&](const Json& v) {
        if (v.isArray()) {
            for (const Json& item : v.items())
                if (mlabUsed(item)) return true;
            return false;
        }
        if (!v.isObject()) return false;
        for (const auto& [key, value] : v.members()) {
            if (key == "$func" && value.isString() && value.asString().rfind("mlab.", 0) == 0) return true;
            if (mlabUsed(value)) return true;
        }
        return false;
    };
    bool cyclers = false, bytes = false;
    for (const auto& entry : figure.rc) cyclers = cyclers || usesCycler(entry.second);
    const std::function<void(const Call&)> scan = [&](const Call& call) {
        cyclers = cyclers || std::any_of(call.args.begin(), call.args.end(), usesCycler) ||
                  std::any_of(call.kwargs.begin(), call.kwargs.end(), [](const auto& kw) { return usesCycler(kw.second); });
        for (const auto& a : call.args) bytes = bytes || holds(a, "$bytes");
        for (const auto& kw : call.kwargs) bytes = bytes || holds(kw.second, "$bytes");
        for (const auto& a : call.args) mlabModule = mlabModule || mlabUsed(a);
        for (const auto& kw : call.kwargs) mlabModule = mlabModule || mlabUsed(kw.second);
        colorsModule = colorsModule || call.on == "colors" || call.on == "colors.LinearSegmentedColormap";
        triModule = triModule || call.on == "mtri";
        mplModule = mplModule || call.on.rfind("mpl.", 0) == 0;
        patchesModule = patchesModule || call.on == "mpatches";
        collectionsModule = collectionsModule || call.on == "mcoll";
        linesModule = linesModule || call.on == "mlines";
        art3dModule = art3dModule || call.on == "art3d";
        textModule = textModule || call.on == "mtext";
        tickerModule = tickerModule || call.on == "mticker";
        datesModule = datesModule || call.on == "mdates";
        transformsModule = transformsModule || call.on == "mtransforms" || call.on == "mtransforms.Affine2D";
        offsetboxModule = offsetboxModule || call.on == "offsetbox";
        effectsModule = effectsModule || call.on == "patheffects";
        axesGridModule = axesGridModule || call.on == "axes_grid1";
        axesDividerModule = axesDividerModule || call.on == "axes_divider";
        insetModule = insetModule || call.on == "inset_locator";
        anchoredModule = anchoredModule || call.on == "anchored_artists";
        parasiteModule = parasiteModule || call.on == "parasite_axes";
        rgbModule = rgbModule || call.on == "axes_rgb";
        for (const auto& kw : call.kwargs) axisartistModule = axisartistModule || mentionsAxesClass(kw.second, "axisartist");
        for (const char* module : {"angle_helper", "floating_axes", "grid_finder", "grid_helper_curvelinear"}) {
            bool used = call.on == module;
            for (const auto& kw : call.kwargs) used = used || mentionsAxesClass(kw.second, module);
            if (used) gridModules.insert(module);
        }
        polarModule = polarModule || call.on == "PolarAxes";
        axesSizeModule = axesSizeModule || call.on == "axes_size";
        sankeyModule = sankeyModule || call.on == "sankey";
        pathModule = pathModule || call.on == "mpath" || call.on == "mpath.Path";
        for (const auto& a : call.args) datetimes = datetimes || uses(a, true), numpy = numpy || uses(a, false);
        for (const auto& kw : call.kwargs) datetimes = datetimes || uses(kw.second, true), numpy = numpy || uses(kw.second, false);
        for (const Call& inside : call.calls) scan(inside);
    };
    for (const Call& call : figure.calls) scan(call);
    const std::string columns = tables ? tables->lines() : "";
    const bool files = tables && tables->readsFiles();
    numpy = numpy || !columns.empty();
    std::string gridImport;
    for (const std::string& module : gridModules) gridImport += (gridImport.empty() ? "from mpl_toolkits.axisartist import " : ", ") + module;
    if (!gridImport.empty()) gridImport += "\n";
    std::string out = "# Written by calculate-plot " + std::string(version) +
                      ": this script draws the same figure with Matplotlib 3.11.2.\n" +
                      std::string(files ? "import csv\n" : "") + std::string(datetimes ? "import datetime\n" : "") +
                      "import locale\n" + std::string(files ? "import pathlib\n" : "") +
                      std::string(bytes ? "from base64 import b64decode\nfrom io import BytesIO\n" : "") + "\n" +
                      std::string(mplModule ? "import matplotlib as mpl\n" : "") + "import matplotlib.pyplot as plt\n" + std::string(cyclers ? "from cycler import cycler\n" : "") + std::string(colorsModule ? "from matplotlib import colors\n" : "") +
                      std::string(mlabModule ? "from matplotlib import mlab\n" : "") +
                      std::string(offsetboxModule ? "from matplotlib import offsetbox\n" : "") +
                      std::string(effectsModule ? "from matplotlib import patheffects\n" : "") +
                      std::string(sankeyModule ? "from matplotlib import sankey\n" : "") +
                      std::string(collectionsModule ? "import matplotlib.collections as mcoll\n" : "") +
                      std::string(datesModule ? "import matplotlib.dates as mdates\n" : "") +
                      std::string(linesModule ? "import matplotlib.lines as mlines\n" : "") +
                      std::string(patchesModule ? "import matplotlib.patches as mpatches\n" : "") +
                      std::string(pathModule ? "import matplotlib.path as mpath\n" : "") +
                      std::string(textModule ? "import matplotlib.text as mtext\n" : "") +
                      std::string(tickerModule ? "import matplotlib.ticker as mticker\n" : "") +
                      std::string(transformsModule ? "import matplotlib.transforms as mtransforms\n" : "") +
                      std::string(triModule ? "import matplotlib.tri as mtri\n" : "") + (tables ? tables->pathImport() : "") +
                      std::string(numpy ? "import numpy as np\n" : "") +
                      std::string(axesGridModule ? "from mpl_toolkits import axes_grid1\n" : "") +
                      std::string(parasiteModule ? "from mpl_toolkits.axes_grid1 import parasite_axes\n" : "") +
                      std::string(polarModule ? "from matplotlib.projections import PolarAxes\n" : "") +
                      std::string(axisartistModule ? "from mpl_toolkits import axisartist\n" : "") +
                      gridImport +
                      std::string(rgbModule ? "from mpl_toolkits.axes_grid1 import axes_rgb\n" : "") +
                      std::string(anchoredModule ? "from mpl_toolkits.axes_grid1 import anchored_artists\n" : "") +
                      std::string(insetModule ? "from mpl_toolkits.axes_grid1 import inset_locator\n" : "") +
                      std::string(axesDividerModule ? "from mpl_toolkits.axes_grid1 import axes_divider\n" : "") +
                      std::string(axesSizeModule ? "from mpl_toolkits.axes_grid1 import axes_size\n" : "") +
                      std::string(art3dModule ? "from mpl_toolkits.mplot3d import art3d\n" : "") + "\n"
                      // HarfBuzz takes the language of a text that sets none from LC_CTYPE, the first
                      // time it shapes one; the measuring of a text never uses the text's own language,
                      // so rcParams["text.language"] alone would not do.
                      "# Text is shaped for the language of the locale: this is the one the figure was made with.\n"
                      "try:\n"
                      "    locale.setlocale(locale.LC_CTYPE, \"C.UTF-8\")\n"
                      "except locale.Error:\n"
                      "    locale.setlocale(locale.LC_CTYPE, \"C\")\n\n";
    if (!columns.empty()) out += columns + "\n";
    if (!figure.style.isNull()) out += "plt.style.use(" + python(figure.style) + ")\n";
    if (!figure.rc.empty()) {
        out += "plt.rcParams.update({\n";
        for (const auto& [key, value] : figure.rc) out += "    " + svg::pythonStrRepr(key) + ": " + python(value) + ",\n";
        out += "})\n";
    }
    const std::function<void(const Call&, const std::string&)> write = [&](const Call& call, const std::string& indent) {
        if (call.method == "__setitem__") return void(out += indent + call.on + "[" + python(call.args[0]) + "] = " + python(call.args[1]) + "\n");
        std::string line = indent + (call.isBlock() ? "with " : "");
        for (std::size_t i = 0; i < call.as.size(); ++i) line += (i ? ", " : "") + call.as[i];
        if (!call.as.empty()) line += " = ";
        const bool item = call.method == "__getitem__";
        line += (call.on.empty() ? std::string("plt") : call.on) + (item ? "[" : call.method == "__call__" ? "(" : "." + call.method + "(");
        bool first = true;
        for (const auto& a : call.args) {
            line += (first ? "" : ", ") + python(a);
            first = false;
        }
        for (const auto& [key, value] : call.kwargs) {
            line += (first ? "" : ", ") + key + "=" + python(value);
            first = false;
        }
        out += line + (call.isBlock() ? "):\n" : item ? "]\n" : ")\n");
        for (const Call& inside : call.calls) write(inside, indent + "    ");
        if (call.isBlock() && call.calls.empty()) out += indent + "    pass\n";
    };
    for (const Call& call : figure.calls) write(call, "");
    out += "\nif __name__ == \"__main__\":\n    plt.show()\n";
    return out;
}

}  // namespace calculate_plot::model
