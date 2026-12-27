#include "tables/script.hpp"

#include "support/pyformat.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>

namespace calculate_plot::tables {

using Kind = ExpressionNode::Kind;
using Type = ColumnType;

struct TableCode::Parsed {
    const Table& table;
    std::string text;
    Expression parts;
    std::vector<PartValue> values;

    int whole() const { return int(parts.size()) - 1; }
};

namespace {

bool isLetterOrDigit(char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }

// A Python name made of any text: "odd name" is odd_name. `otherwise` begins it when the text has no letter to begin with.
std::string nameOf(const std::string& text, const std::string& otherwise) {
    if (isPlainName(text) && text.rfind("__", 0) != 0) return text;
    std::string out;
    for (const char c : text) {
        if (isLetterOrDigit(c)) out += c;
        else if (!out.empty() && out.back() != '_') out += '_';
    }
    while (!out.empty() && out.back() == '_') out.pop_back();
    if (out.empty()) return otherwise;
    return out[0] >= '0' && out[0] <= '9' ? otherwise + "_" + out : out;
}

std::string pythonReal(double v) { return std::isnan(v) ? "np.nan" : std::isinf(v) ? (v < 0 ? "-np.inf" : "np.inf") : support::pythonRepr(v); }

bool isAtom(const ExpressionNode& n) {
    switch (n.kind) {
    case Kind::Integer: case Kind::Real: case Kind::Boolean: case Kind::Text: case Kind::Column: case Kind::Index: case Kind::Subset: case Kind::Function: case Kind::Region: return true;
    default: return false;
    }
}

bool isComparison(Kind k) {
    return k == Kind::Less || k == Kind::LessEqual || k == Kind::Greater || k == Kind::GreaterEqual || k == Kind::Equal || k == Kind::NotEqual;
}

// a < b < c: its comparisons have the place of the whole
bool isChain(const Expression& e, const ExpressionNode& n) {
    const ExpressionNode* first = n.kind == Kind::And ? &e[n.arguments[0]] : nullptr;
    return first && isComparison(first->kind) && first->begin == n.begin && first->end == n.end;
}

std::string joined(const std::vector<std::string>& parts, const std::string& by) {
    std::string out;
    for (const std::string& p : parts) out += (out.empty() ? "" : by) + p;
    return out;
}

}  // namespace

TableCode::TableCode(TableData data, std::set<std::string> taken) : data_(data), taken_(std::move(taken)) {
    // the modules and the functions of Python that a script may use
    taken_.insert({"plt", "np", "colors", "mtri", "mlab", "locale", "datetime", "csv", "pathlib", "float", "len", "open", "enumerate"});
    path_ = freeName("Path", "matplotlib");
    reader_ = freeName("read_table", "csv");
}

std::string TableCode::freeName(const std::string& name, const std::string& prefix, bool plainNames) {
    const auto isFree = [&](const std::string& n) { return !taken_.count(n) && !(plainNames && isReserved(n)); };
    std::string out = name;
    if (!isFree(out)) out = prefix + "_" + name;
    for (int i = 2; !isFree(out); ++i) out = prefix + "_" + name + "_" + std::to_string(i);
    taken_.insert(out);
    return out;
}

TableCode::Used& TableCode::used(const Table& table) {
    Used& u = used_[&table];
    if (u.prefix.empty()) u.prefix = nameOf(table.name, "table");
    return u;
}

// The table's file, read into a dictionary of lists of texts
std::string TableCode::dictionary(const Table& table) {
    Used& u = used(table);
    if (!u.variable.empty()) return u.variable;
    u.variable = freeName(u.prefix, "table");
    const auto lower = [](std::string s) {  // (some systems do not tell A.csv from a.csv)
        for (char& c : s)
            if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
        return s;
    };
    std::string file = u.prefix;
    for (int i = 2; !fileNames_.insert(lower(file)).second; ++i) file = u.prefix + "_" + std::to_string(i);
    files.push_back({file + ".csv", writeCsv(table)});
    // (Python's csv takes fields of up to 128 KiB unless told otherwise)
    for (const std::string& name : table.columnNames())
        for (std::size_t row = 0; table.column(name)->type() == Type::Text && row < table.rows(); ++row)
            longFields_ = longFields_ || table.column(name)->text(row).size() > 131072;
    lines_ += u.variable + " = " + reader_ + "('" + file + ".csv')\n";
    return u.variable;
}

std::string TableCode::rowCount(const Table& table) {
    if (data_ == TableData::Inline || table.columnNames().empty()) return std::to_string(table.rows());
    const std::string from = dictionary(table);
    return "len(" + from + "[" + support::pythonStrRepr(table.columnNames()[0]) + "])";
}

std::string TableCode::columnVariable(const Table& table, const std::string& name) {
    Used& u = used(table);
    std::string& variable = u.columns[name];
    if (!variable.empty()) return variable;
    const Column& c = *table.column(name);
    const bool anyMissing = c.missingCount() > 0;
    std::string values, type;
    if (data_ == TableData::Beside) {
        const std::string texts = dictionary(table) + "[" + support::pythonStrRepr(name) + "]";
        const auto withDefault = [&](const std::string& missing) { return anyMissing ? "[value or '" + missing + "' for value in " + texts + "]" : texts; };
        switch (c.type()) {
        case Type::Integer: values = withDefault("0"), type = "np.int64"; break;
        case Type::Real: values = withDefault("nan"), type = "float"; break;
        case Type::Boolean: values = "[value == 'True' for value in " + texts + "]", type = "np.bool"; break;
        case Type::Text: values = texts, type = "np.str_"; break;
        case Type::Time: values = texts, type = "'datetime64[ns]'"; break;
        }
    } else {
        std::vector<std::string> written;
        for (std::size_t row = 0; row < c.size(); ++row) {
            switch (c.type()) {
            case Type::Integer: written.push_back(std::to_string(c.integer(row))), type = "np.int64"; break;
            case Type::Real: written.push_back(pythonReal(c.real(row))), type = "float"; break;
            case Type::Boolean: written.push_back(c.boolean(row) ? "True" : "False"), type = "np.bool"; break;
            case Type::Text: written.push_back(support::pythonStrRepr(std::string(c.text(row)))), type = "np.str_"; break;
            case Type::Time: written.push_back(c.missing(row) ? "''" : "'" + writtenTime(c.time(row)) + "'"), type = "'datetime64[ns]'"; break;
            }
        }
        if (type.empty()) type = "float";  // (no rows)
        values = "[" + joined(written, ", ") + "]";
    }
    variable = freeName(nameOf(name, "column"), u.prefix);
    lines_ += variable + " = np.array(" + values + ", dtype=" + type + ")\n";
    return variable;
}

std::string TableCode::rowsAt(const Table& table, const std::vector<std::size_t>& rows) {
    std::vector<std::string> numbers;
    for (const std::size_t row : rows) numbers.push_back(std::to_string(row));
    return "np.isin(np.arange(" + rowCount(table) + "), [" + joined(numbers, ", ") + "])";
}

// Where a column is missing, which its array does not tell: a missing real is NaN there, and so may be one that is not
std::string TableCode::missingVariable(const Table& table, const std::string& name) {
    const std::string column = columnVariable(table, name);
    std::string& variable = used(table).missing[name];
    if (!variable.empty()) return variable;
    const Column& c = *table.column(name);
    std::vector<std::size_t> rows;
    bool emptyTexts = false;  // (which the file writes as it does missing ones)
    for (std::size_t row = 0; row < c.size(); ++row) {
        if (c.missing(row)) rows.push_back(row);
        else emptyTexts = emptyTexts || (c.type() == Type::Text && c.text(row).empty());
    }
    const std::string where = data_ == TableData::Beside && !emptyTexts
                                  ? "np.array([value == '' for value in " + dictionary(table) + "[" + support::pythonStrRepr(name) + "]], dtype=np.bool)"
                                  : rowsAt(table, rows);
    variable = freeName(column + "_missing", used(table).prefix);
    lines_ += variable + " = " + where + "\n";
    return variable;
}

std::string TableCode::indexVariable(const Table& table) {
    std::string& variable = used(table).index;
    if (variable.empty()) {
        const std::string count = rowCount(table);
        variable = freeName("index", used(table).prefix, false);
        lines_ += variable + " = np.arange(" + count + ")\n";
    }
    return variable;
}

std::string TableCode::subsetVariable(const Table& table, const std::string& name) {
    std::string& variable = used(table).subsets[name];
    if (!variable.empty()) return variable;
    const Subset& s = *table.subset(name);
    std::string rows;
    if (!s.expression.empty()) {
        rows = finished(parsed(table, s.expression), "").text;
    } else {
        std::vector<std::size_t> numbers;
        for (std::size_t row = 0; row < s.rows.size(); ++row)
            if (s.rows[row]) numbers.push_back(row);
        rows = rowsAt(table, numbers);
    }
    variable = freeName(name, used(table).prefix);
    lines_ += variable + " = " + rows + "\n";
    return variable;
}

TableCode::Parsed TableCode::parsed(const Table& table, const std::string& text) {
    ExpressionError error;
    Parsed out{table, text, *parseExpression(text, table, &error), {}};
    out.values = *checkParts(out.parts, table, &error);
    return out;
}

// A part, without the parentheses around it: as it was written, but for the names, for what NumPy writes otherwise ("and", "or",
// "not", a < b < c) and for what it would not do so (a text beside a time, a number among a region's columns)
std::string TableCode::code(const Parsed& e, int part) {
    const ExpressionNode& n = e.parts[part];
    const bool chain = isChain(e.parts, n);
    switch (n.kind) {
    case Kind::Column: return columnVariable(e.table, n.text);
    case Kind::Index: return indexVariable(e.table);
    case Kind::Subset: return subsetVariable(e.table, n.text);
    case Kind::Text: return support::pythonStrRepr(n.text);
    case Kind::Not:
        if (n.ofConditions) return (e.values[n.arguments[0]].python ? "not (" : "~(") + code(e, n.arguments[0]) + ")";
        break;
    case Kind::And:
    case Kind::Or:
        if (chain || n.ofConditions) {
            std::vector<std::string> conditions;
            for (const int a : n.arguments) {
                const ExpressionNode& c = e.parts[a];
                if (!chain) {
                    conditions.push_back("(" + code(e, a) + ")");
                    continue;
                }
                static const std::map<Kind, std::string> kSigns = {{Kind::Less, " < "}, {Kind::LessEqual, " <= "}, {Kind::Greater, " > "},
                                                                   {Kind::GreaterEqual, " >= "}, {Kind::Equal, " == "}, {Kind::NotEqual, " != "}};
                const bool leftIsTime = e.values[c.arguments[0]].type == Type::Time, rightIsTime = e.values[c.arguments[1]].type == Type::Time;
                conditions.push_back("(" + (rightIsTime ? asTime(e, c.arguments[0]) : operand(e, c.arguments[0])) + kSigns.at(c.kind) +
                                     (leftIsTime ? asTime(e, c.arguments[1]) : operand(e, c.arguments[1])) + ")");
            }
            return joined(conditions, n.kind == Kind::And ? " & " : " | ");
        }
        break;
    default: break;
    }
    if (n.kind == Kind::Region) usesPath_ = true;
    std::string out = n.kind == Kind::Region ? path_ : "";
    std::size_t at = n.begin + (n.kind == Kind::Region ? 4 : 0);  // (after "Path")
    for (const int a : n.arguments) {
        const ExpressionNode& argument = e.parts[a];
        out += e.text.substr(at, argument.begin - at);
        at = argument.end;
        if (n.kind == Kind::Region) out += perRow(e, a);
        else if (isComparison(n.kind) && e.values[n.arguments[a == n.arguments[0]]].type == Type::Time) out += asTime(e, a);
        // (NumPy refuses all the rows for one negative power, and a missing one may seem to be)
        else if (n.kind == Kind::Power && a == n.arguments[1] && e.values[part].type == Type::Integer && mayMiss(e, a))
            out += "np.where(" + missingRows(e, a) + ", 0, " + code(e, a) + ")";
        else out += code(e, a);
    }
    return out + e.text.substr(at, n.end - at);
}

std::string TableCode::operand(const Parsed& e, int part) { return isAtom(e.parts[part]) ? code(e, part) : "(" + code(e, part) + ")"; }

// What is compared with a time
std::string TableCode::asTime(const Parsed& e, int part) {
    if (e.values[part].type != Type::Text) return operand(e, part);
    std::int64_t time = 0;
    bool hasZone = false;
    const bool literal = e.parts[part].kind == Kind::Text && readTime(e.parts[part].text, &time, &hasZone);
    return "np.datetime64(" + (literal ? "'" + writtenTime(time) + "'" : code(e, part)) + ", 'ns')";
}

// A value for each row, of a part that may be one for all
std::string TableCode::perRow(const Parsed& e, int part) {
    return e.values[part].single ? "np.full(" + rowCount(e.table) + ", " + code(e, part) + ")" : code(e, part);
}

bool TableCode::mayMiss(const Parsed& e, int part) {
    const ExpressionNode& n = e.parts[part];
    if (n.kind == Kind::Column) return e.table.column(n.text)->missingCount() > 0;
    if (n.kind == Kind::Subset) {
        const Subset& s = *e.table.subset(n.text);
        if (s.expression.empty()) return false;
        const Parsed of = parsed(e.table, s.expression);
        return mayMiss(of, of.whole());
    }
    return std::any_of(n.arguments.begin(), n.arguments.end(), [&](int a) { return mayMiss(e, a); });
}

// Conditions: a row is missing in a part when one of them is true
std::vector<std::string> TableCode::missingTerms(const Parsed& e, int part) {
    const ExpressionNode& n = e.parts[part];
    if (!mayMiss(e, part)) return {};
    if (n.kind == Kind::Column) return {missingVariable(e.table, n.text)};
    if (n.kind == Kind::Subset) {
        const Parsed of = parsed(e.table, e.table.subset(n.text)->expression);
        return missingTerms(of, of.whole());
    }
    std::vector<std::string> out;
    const auto add = [&](const std::vector<std::string>& terms) {
        for (const std::string& t : terms)
            if (std::find(out.begin(), out.end(), t) == out.end()) out.push_back(t);
    };
    if (n.kind == Kind::Function && n.text == "where") {  // the condition, and the value that it chooses
        add(missingTerms(e, n.arguments[0]));
        const std::vector<std::string> x = missingTerms(e, n.arguments[1]), y = missingTerms(e, n.arguments[2]);
        const auto any = [](const std::vector<std::string>& terms) { return terms.empty() ? "False" : joined(terms, " | "); };
        if (x == y) add(x);
        else add({"np.where(" + code(e, n.arguments[0]) + ", " + any(x) + ", " + any(y) + ")"});
        return out;
    }
    for (const int a : n.arguments) add(missingTerms(e, a));
    return out;
}

std::string TableCode::missingRows(const Parsed& e, int part) { return joined(missingTerms(e, part), " | "); }

// Whether NumPy itself gives, where a part is missing, what is drawn for a missing value: NaN, false, "" (or NaT)
bool TableCode::settles(const Parsed& e, int part) {
    const ExpressionNode& n = e.parts[part];
    if (!mayMiss(e, part)) return true;
    const Type type = e.values[part].type;
    // every argument that may be missing is of these types and settles
    const auto all = [&](std::initializer_list<Type> types) {
        return std::all_of(n.arguments.begin(), n.arguments.end(), [&](int a) {
            return !mayMiss(e, a) || (std::find(types.begin(), types.end(), e.values[a].type) != types.end() && settles(e, a));
        });
    };
    switch (n.kind) {
    case Kind::Column: return type != Type::Integer;
    case Kind::Subset: return true;
    case Kind::Negate: case Kind::Plus: case Kind::Add: case Kind::Subtract: case Kind::Multiply: case Kind::Divide: case Kind::FloorDivide: case Kind::Modulo:
        return type == Type::Real && all({Type::Real});
    case Kind::Less: case Kind::LessEqual: case Kind::Greater: case Kind::GreaterEqual: case Kind::Equal:
        return all({Type::Real, Type::Time});  // (false of NaN and NaT)
    case Kind::And: return type == Type::Boolean && all({Type::Boolean});
    case Kind::Function:
        if (n.text == "where") return !mayMiss(e, n.arguments[0]) && type != Type::Integer && all({type});
        return type == Type::Real && n.text != "hypot" && all({Type::Real});  // (hypot(inf, nan) is inf)
    default: return false;
    }
}

// The whole expression: a value for each row, those of missing rows as they are drawn
TableCode::Code TableCode::finished(const Parsed& e, const std::string& subset) {
    const int whole = e.whole();
    const PartValue value = e.values[whole];
    if (value.single) return {perRow(e, whole), true};
    // (whole numbers become real ones only where a missing one is drawn)
    const auto noneIsDrawn = [&] {
        ExpressionError error;
        const auto rows = subset.empty() ? std::vector<bool>(e.table.rows(), true) : *subsetRows(e.table, subset, &error);
        const Column values = *evaluateExpression(e.text, e.table, &error);
        for (std::size_t row = 0; row < rows.size(); ++row)
            if (rows[row] && values.missing(row)) return false;
        return true;
    };
    if (settles(e, whole) || value.type == Type::Time || (value.type == Type::Integer && noneIsDrawn())) return {code(e, whole), isAtom(e.parts[whole])};
    const std::vector<std::string> terms = missingTerms(e, whole);
    const std::string missing = joined(terms, " | ");
    if (value.type == Type::Boolean) return {operand(e, whole) + " & ~" + (terms.size() > 1 ? "(" + missing + ")" : missing), false};
    return {"np.where(" + missing + ", " + (value.type == Type::Text ? "''" : "np.nan") + ", " + code(e, whole) + ")", true};
}

std::string TableCode::column(const Table& table, const std::string& name, const std::string& subset) {
    std::string quoted;
    for (const char c : name) {
        if (c == '\\' || c == '"') quoted += '\\';
        quoted += c == '\n' ? "\\n" : c == '\r' ? "\\r" : std::string(1, c);
    }
    return expression(table, "col(\"" + quoted + "\")", subset);
}

std::string TableCode::grid(const Table& table, const std::string& x, const std::string& y, const std::string& axis, const std::string& z, const std::string& subset) {
    const std::string xs = column(table, x, ""), ys = column(table, y, ""), zs = z.empty() ? "" : column(table, z, "");
    const auto indexed = [](const std::string& text, const std::string& rows) { return (isPlainName(text) || text.rfind("np.where(", 0) == 0 ? text : "(" + text + ")") + "[" + rows + "]"; };
    const auto named = [&](const std::string& name, const std::string& text) {
        const std::string variable = freeName(nameOf(name, "column") + "_grid", used(table).prefix);
        lines_ += variable + " = " + text + "\n";
        return variable;
    };
    const std::string chosen = subset.empty() ? "" : " & (" + finished(parsed(table, subset), "").text + ")";
    Used::Grid& g = used(table).grids[{x, y, subset}];
    if (g.rows.empty()) {
        g.rows = freeName("on_grid", used(table).prefix);
        lines_ += g.rows + " = np.isfinite(" + xs + ") & np.isfinite(" + ys + ")" + chosen + "\n";
        g.x = named(x, "np.unique(" + indexed(xs, g.rows) + ")");
        g.y = named(y, "np.unique(" + indexed(ys, g.rows) + ")");
    }
    if (!axis.empty()) return axis == "x" ? g.x : g.y;
    std::string& matrix = g.matrices[z];
    if (matrix.empty()) {
        matrix = named(z, "np.full((" + g.y + ".size, " + g.x + ".size), np.nan)");
        lines_ += matrix + "[np.searchsorted(" + g.y + ", " + indexed(ys, g.rows) + "), np.searchsorted(" + g.x + ", " + indexed(xs, g.rows) + ")] = " + indexed(zs, g.rows) + "\n";
    }
    return matrix;
}

std::string TableCode::expression(const Table& table, const std::string& text, const std::string& subset) {
    const Parsed e = parsed(table, text);
    Code out = finished(e, subset);
    const bool texts = e.values[e.whole()].type == Type::Text;
    if (!out.atom && (texts || !subset.empty())) out.text = "(" + out.text + ")";
    if (!subset.empty()) out.text += "[" + finished(parsed(table, subset), "").text + "]";
    // (matplotlib takes some lists of texts, but not arrays of them)
    return texts ? out.text + ".tolist()" : out.text;
}

std::string TableCode::fit(const std::string& x, const std::string& y, int degree, bool places) {
    if (fitter_.empty()) fitter_ = freeName("fitted", "polynomial");
    const std::string call = fitter_ + "(" + x + ", " + y + ", " + std::to_string(degree) + ")";
    auto known = fits_.find(call);
    if (known == fits_.end()) {
        const std::string xs = freeName("x_fit", "line"), ys = freeName("y_fit", "line");
        lines_ += xs + ", " + ys + " = " + call + "\n";
        known = fits_.emplace(call, std::make_pair(xs, ys)).first;
    }
    return places ? known->second.first : known->second.second;
}

std::string TableCode::lines() const {
    std::string out;
    if (!files.empty())
        out += "\ndef " + reader_ + "(file_name):\n"
               "    \"\"\"The columns of a CSV file beside this script, by their names, as lists of texts.\"\"\"\n"
               "    with open(pathlib.Path(__file__).with_name(file_name), encoding=\"utf-8\", newline=\"\") as file:\n"
               "        names, *rows = csv.reader(file)\n"
               "    return {name: [row[i] for row in rows] for i, name in enumerate(names)}\n\n\n";
    if (!fitter_.empty())
        out += std::string(out.empty() ? "\n" : "") + "def " + fitter_ + "(x, y, degree):\n"
               "    \"\"\"Points of the polynomial that fits x and y best, by least squares, where both are numbers.\"\"\"\n"
               "    x, y = np.asarray(x, dtype=float), np.asarray(y, dtype=float)\n"
               "    used = np.isfinite(x) & np.isfinite(y)\n"
               "    places = np.linspace(x[used].min(), x[used].max(), 200)\n"
               "    return places, np.polyval(np.polyfit(x[used], y[used], degree), places)\n\n\n";
    if (longFields_) out += "csv.field_size_limit(2**31 - 1)\n";
    return out + lines_;
}

}  // namespace calculate_plot::tables
