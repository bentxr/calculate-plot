#include "support/c_locale.hpp"
#include "support/pylambda.hpp"
#include "tables/expression.hpp"
#include "tables/numpy_arithmetic.hpp"
#include "tables/polygon.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

namespace calculate_plot {

const char* tables::described(ColumnType type) {
    switch (type) {
    case ColumnType::Integer: return "a whole number";
    case ColumnType::Real: return "a real number";
    case ColumnType::Boolean: return "a condition";
    case ColumnType::Text: return "a text";
    default: return "a time";
    }
}

namespace {

using tables::described;
using tables::Expression;
using tables::ExpressionNode;
using Kind = ExpressionNode::Kind;
using Type = ColumnType;

// The value of a part of an expression: a value for each row, or one for all.
struct Value {
    Type type = Type::Real;
    bool single = false;  // one value for all the rows
    bool python = false;  // a single one that is Python's own, made of literals alone: its arithmetic is Python's
    // The values, in the one that `type` uses
    std::vector<std::int64_t> integers;  // Integer and Time
    std::vector<double> reals;
    std::vector<std::uint8_t> booleans;
    std::vector<std::string> texts;
    std::vector<std::uint8_t> missing;  // empty: no row is

};


bool isNumeric(Type t) { return t == Type::Integer || t == Type::Real || t == Type::Boolean; }

// The values of a number or a condition as float64 or int64 (which a real is never asked for)
template <typename T> std::vector<T> converted(Value v) {
    if (v.type == Type::Boolean) return std::vector<T>(v.booleans.begin(), v.booleans.end());
    if constexpr (std::is_same_v<T, double>)
        if (v.type == Type::Real) return std::move(v.reals);
    if constexpr (std::is_same_v<T, std::int64_t>) return std::move(v.integers);
    else return std::vector<T>(v.integers.begin(), v.integers.end());
}

const char* signOf(const ExpressionNode& n) {
    switch (n.kind) {
    case Kind::Negate:
    case Kind::Subtract: return "-";
    case Kind::Plus:
    case Kind::Add: return "+";
    case Kind::Not: return n.ofConditions ? "not" : "~";
    case Kind::Multiply: return "*";
    case Kind::Divide: return "/";
    case Kind::FloorDivide: return "//";
    case Kind::Modulo: return "%";
    case Kind::Power: return "**";
    case Kind::And: return n.ofConditions ? "and" : "&";
    case Kind::Or: return n.ofConditions ? "or" : "|";
    case Kind::Less: return "<";
    case Kind::LessEqual: return "<=";
    case Kind::Greater: return ">";
    case Kind::GreaterEqual: return ">=";
    case Kind::Equal: return "==";
    default: return "!=";
    }
}

constexpr std::int64_t kExact = std::int64_t(1) << 53;  // a double holds every whole number up to here

// The values of the subsets that an expression uses, each computed once
using SubsetValues = std::map<std::string, Value, std::less<>>;

class Evaluator {
public:
    // Without `values` the table's columns are taken as if they had no rows: enough to know the type of the result
    Evaluator(const Expression& e, const Table& table, bool values, SubsetValues* subsets, ExpressionError* error)
        : e_(e), table_(table), rows_(values ? table.rows() : 0), checking_(!values), subsets_(subsets), error_(error) {}

    // *parts, when it is given, takes what every part is
    std::optional<Value> run(std::vector<tables::PartValue>* parts = nullptr) {
        // each value is let go after its last use
        std::vector<int> uses(e_.size(), 0);
        for (const ExpressionNode& n : e_)
            for (const int a : n.arguments) ++uses[a];
        results_.resize(e_.size());
        for (std::size_t i = 0; i < e_.size(); ++i) {
            std::vector<Value> arguments;
            for (const int a : e_[i].arguments) arguments.push_back(--uses[a] == 0 ? std::move(results_[a]) : results_[a]);
            if (!evaluate(e_[i], std::move(arguments), &results_[i])) return std::nullopt;
            if (parts) parts->push_back({results_[i].type, results_[i].single, results_[i].python});
        }
        return std::move(results_.back());
    }

private:
    const Expression& e_;
    const Table& table_;
    std::size_t rows_;
    bool checking_;
    SubsetValues* subsets_;
    ExpressionError* error_;
    std::vector<Value> results_;

    bool fail(const ExpressionNode& n, const std::string& message) { return *error_ = {message, n.begin, n.end}, false; }
    bool doesNotWork(const ExpressionNode& n, const Value& a) {
        return fail(n, std::string("'") + signOf(n) + "' does not work with " + described(a.type));
    }
    bool doesNotWork(const ExpressionNode& n, const Value& a, const Value& b) {
        return fail(n, std::string("'") + signOf(n) + "' does not work with " + described(a.type) + " and " + described(b.type));
    }
    bool tooLarge(const ExpressionNode& n) { return fail(n, "this whole number needs more than 64 bits"); }

    bool evaluate(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        switch (n.kind) {
        case Kind::Integer: return *out = literal(Type::Integer), out->integers = {n.integer}, true;
        case Kind::Real: return *out = literal(Type::Real), out->reals = {n.real}, true;
        case Kind::Boolean: return *out = literal(Type::Boolean), out->booleans = {n.boolean}, true;
        case Kind::Text: return *out = literal(Type::Text), out->texts = {n.text}, true;
        case Kind::Column: return *out = column(*table_.column(n.text)), true;
        case Kind::Index:
            out->type = Type::Integer;
            out->integers.resize(rows_);
            for (std::size_t i = 0; i < rows_; ++i) out->integers[i] = std::int64_t(i);
            return true;
        case Kind::Negate:
        case Kind::Plus: return signChange(n, std::move(a[0]), out);
        case Kind::Not: return negation(n, std::move(a[0]), out);
        case Kind::And:
        case Kind::Or: return logic(n, std::move(a), out);
        case Kind::Less:
        case Kind::LessEqual:
        case Kind::Greater:
        case Kind::GreaterEqual:
        case Kind::Equal:
        case Kind::NotEqual: return comparison(n, std::move(a[0]), std::move(a[1]), out);
        case Kind::Subset: return subset(n, out);
        case Kind::Region: return region(n, std::move(a[0]), std::move(a[1]), out);
        case Kind::Function: return function(n, std::move(a), out);
        default: return arithmetic(n, std::move(a[0]), std::move(a[1]), out);
        }
    }

    static Value literal(Type type) {
        Value v;
        v.type = type;
        v.single = v.python = true;
        return v;
    }

    Value column(const Column& c) const {
        Value v;
        v.type = c.type();
        for (std::size_t i = 0; i < rows_; ++i) {
            switch (v.type) {
            case Type::Integer: v.integers.push_back(c.integer(i)); break;
            case Type::Real: v.reals.push_back(c.real(i)); break;
            case Type::Boolean: v.booleans.push_back(c.boolean(i)); break;
            case Type::Text: v.texts.emplace_back(c.text(i)); break;
            case Type::Time: v.integers.push_back(c.time(i)); break;
            }
        }
        if (rows_ > 0 && c.missingCount() > 0) {
            v.missing.resize(rows_);
            for (std::size_t i = 0; i < rows_; ++i) v.missing[i] = c.missing(i);
        }
        return v;
    }

    // out[i] = f(a[i], b[i]), a single value beside each of the other's
    template <typename T, typename R, typename F>
    void each(const std::vector<T>& a, bool aSingle, const std::vector<T>& b, bool bSingle, std::vector<R>* out, F f) const {
        const std::size_t n = aSingle && bSingle ? 1 : rows_, stepA = aSingle ? 0 : 1, stepB = bSingle ? 0 : 1;
        out->resize(n);
        for (std::size_t i = 0; i < n; ++i) (*out)[i] = R(f(a[i * stepA], b[i * stepB]));
    }

    // What the result of an operation on a and b is, before its values
    static Value resultOf(Type type, Value& a, Value& b) {
        Value v;
        v.type = type;
        v.single = a.single && b.single;
        v.python = a.python && b.python;
        v.missing = a.missing.empty() ? std::move(b.missing) : std::move(a.missing);
        for (std::size_t i = 0; i < b.missing.size(); ++i) v.missing[i] |= b.missing[i];
        return v;
    }

    bool signChange(const ExpressionNode& n, Value a, Value* out) {
        if (a.python && a.type == Type::Boolean) {  // (-True is -1)
            a.integers = {a.booleans[0]};
            a.booleans.clear();
            a.type = Type::Integer;
        }
        if (a.type != Type::Integer && a.type != Type::Real) return doesNotWork(n, a);
        if (n.kind == Kind::Negate) {
            for (std::int64_t& v : a.integers) v = tables::wrappedDifference(0, v);
            for (double& v : a.reals) v = -v;
        }
        *out = std::move(a);
        return true;
    }

    bool negation(const ExpressionNode& n, Value a, Value* out) {
        if (n.ofConditions && a.type != Type::Boolean)
            return fail(e_[n.arguments[0]], std::string("'not' takes a condition, not ") + described(a.type));
        // (~True is -2 in Python)
        if (a.type != Type::Integer && (a.type != Type::Boolean || (a.python && !n.ofConditions))) return doesNotWork(n, a);
        for (std::int64_t& v : a.integers) v = ~v;
        for (std::uint8_t& v : a.booleans) v = !v;
        *out = std::move(a);
        return true;
    }

    bool logic(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        if (n.ofConditions)
            for (std::size_t i = 0; i < a.size(); ++i)
                if (a[i].type != Type::Boolean)
                    return fail(e_[n.arguments[i]], std::string("'") + signOf(n) + "' takes conditions, not " + described(a[i].type));
        const bool isAnd = n.kind == Kind::And;
        const auto combine = [isAnd](auto x, auto y) { return isAnd ? x & y : x | y; };
        *out = std::move(a[0]);
        for (std::size_t i = 1; i < a.size(); ++i) {
            Value x = std::move(*out), &y = a[i];
            for (const Value* v : {&x, &y})
                if (v->type != Type::Integer && v->type != Type::Boolean) return doesNotWork(n, x, y);
            const bool conditions = x.type == Type::Boolean && y.type == Type::Boolean;
            *out = resultOf(conditions ? Type::Boolean : Type::Integer, x, y);
            if (conditions) each(x.booleans, x.single, y.booleans, y.single, &out->booleans, combine);
            else each(converted<std::int64_t>(std::move(x)), x.single, converted<std::int64_t>(std::move(y)), y.single, &out->integers, combine);
        }
        return true;
    }

    template <typename T> static bool compare(Kind kind, const T& x, const T& y) {
        switch (kind) {
        case Kind::Less: return x < y;
        case Kind::LessEqual: return x <= y;
        case Kind::Greater: return x > y;
        case Kind::GreaterEqual: return x >= y;
        case Kind::Equal: return x == y;
        default: return x != y;
        }
    }

    // A text written beside a time is one
    bool readAsTime(int node, Value* v) {
        std::int64_t nanoseconds = 0;
        bool hasZone = false;
        if (!tables::readTime(v->texts[0], &nanoseconds, &hasZone))
            return fail(e_[node], "'" + v->texts[0] + "' is not a date such as 2026-02-01 or 2026-02-01 12:30");
        v->type = Type::Time;
        v->integers = {nanoseconds};
        v->texts.clear();
        return true;
    }

    bool comparison(const ExpressionNode& n, Value a, Value b, Value* out) {
        if (a.type == Type::Time && b.type == Type::Text && b.python && !readAsTime(n.arguments[1], &b)) return false;
        if (b.type == Type::Time && a.type == Type::Text && a.python && !readAsTime(n.arguments[0], &a)) return false;
        if (a.type != b.type && !(isNumeric(a.type) && isNumeric(b.type))) return doesNotWork(n, a, b);
        *out = resultOf(Type::Boolean, a, b);
        const auto by = [kind = n.kind](const auto& x, const auto& y) { return compare(kind, x, y); };
        if (a.type == Type::Text) {
            each(a.texts, a.single, b.texts, b.single, &out->booleans, by);
        } else if (a.type != Type::Real && b.type != Type::Real) {
            each(converted<std::int64_t>(std::move(a)), a.single, converted<std::int64_t>(std::move(b)), b.single, &out->booleans, by);
        } else if (out->python) {  // Python compares a whole number and a real one exactly; a long double holds both
            const auto exact = [](const Value& v) {
                return v.type == Type::Real ? (long double)v.reals[0] : v.type == Type::Integer ? (long double)v.integers[0] : (long double)v.booleans[0];
            };
            out->booleans = {compare(n.kind, exact(a), exact(b))};
        } else {
            each(converted<double>(std::move(a)), a.single, converted<double>(std::move(b)), b.single, &out->booleans, by);
        }
        return true;
    }

    bool arithmetic(const ExpressionNode& n, Value a, Value b, Value* out) {
        const bool texts = a.type == Type::Text && b.type == Type::Text && n.kind == Kind::Add;
        if (!texts && !(isNumeric(a.type) && isNumeric(b.type))) return doesNotWork(n, a, b);
        if (texts) {
            *out = resultOf(Type::Text, a, b);
            each(a.texts, a.single, b.texts, b.single, &out->texts, [](const std::string& x, const std::string& y) { return x + y; });
            return true;
        }
        if (a.python && b.python) return pythonArithmetic(n, a, b, out);
        if (a.type == Type::Boolean && b.type == Type::Boolean && n.kind != Kind::Divide) {
            // + and * are "or" and "and"; NumPy has no -, and makes int8 of the others
            if (n.kind != Kind::Add && n.kind != Kind::Multiply) return doesNotWork(n, a, b);
            *out = resultOf(Type::Boolean, a, b);
            each(a.booleans, a.single, b.booleans, b.single, &out->booleans,
                 [add = n.kind == Kind::Add](std::uint8_t x, std::uint8_t y) { return add ? x | y : x & y; });
            return true;
        }
        if (a.type == Type::Real || b.type == Type::Real || n.kind == Kind::Divide) return realArithmetic(n.kind, std::move(a), std::move(b), out);
        // (conditions squared are int8)
        if (n.kind == Kind::Power && a.type == Type::Boolean && !a.single && b.python && b.type == Type::Integer && b.integers[0] == 2)
            return doesNotWork(n, a, b);
        return integerArithmetic(n, std::move(a), std::move(b), out);
    }

    bool integerArithmetic(const ExpressionNode& n, Value a, Value b, Value* out) {
        using I = std::int64_t;
        *out = resultOf(Type::Integer, a, b);
        const std::vector<I> x = converted<I>(std::move(a)), y = converted<I>(std::move(b));
        const auto apply = [&](auto f) { return each(x, a.single, y, b.single, &out->integers, f), true; };
        switch (n.kind) {
        case Kind::Add: return apply(tables::wrappedSum);
        case Kind::Subtract: return apply(tables::wrappedDifference);
        case Kind::Multiply: return apply(tables::wrappedProduct);
        case Kind::FloorDivide: return apply([](I p, I q) { return tables::floorDivide(p, q); });
        case Kind::Modulo: return apply([](I p, I q) { return tables::floorRemainder(p, q); });
        default:
            // (NumPy refuses the whole array for one such exponent; those of missing rows do not count)
            for (std::size_t i = 0; i < (checking_ ? 0 : y.size()); ++i)
                if (y[i] < 0 && (b.single || out->missing.empty() || !out->missing[i]))
                    return fail(n, "a whole number to a negative power: write one of them as a real number, as 2.0");
            return apply(tables::wrappedPower);
        }
    }

    bool realArithmetic(Kind kind, Value a, Value b, Value* out) {
        *out = resultOf(Type::Real, a, b);
        const bool byOne = !a.single && b.single;
        const std::vector<double> x = converted<double>(std::move(a)), y = converted<double>(std::move(b));
        const auto apply = [&](auto f) { return each(x, a.single, y, b.single, &out->reals, f), true; };
        switch (kind) {
        case Kind::Add: return apply([](double p, double q) { return p + q; });
        case Kind::Subtract: return apply([](double p, double q) { return p - q; });
        case Kind::Multiply: return apply([](double p, double q) { return p * q; });
        case Kind::Divide: return apply([](double p, double q) { return p / q; });
        case Kind::FloorDivide: return apply([](double p, double q) { return tables::floorDivide(p, q); });
        case Kind::Modulo: return apply([](double p, double q) { return tables::floorRemainder(p, q); });
        default:
            if (byOne) return apply(tables::powerOfArray);
            return apply([](double p, double q) { return std::pow(p, q); });
        }
    }

    // The value of a subset: a condition for each row
    bool subset(const ExpressionNode& n, Value* out) {
        const auto known = subsets_->find(n.text);
        if (known != subsets_->end()) return *out = known->second, true;
        const Subset& s = *table_.subset(n.text);
        Value v;
        v.type = Type::Boolean;
        if (s.expression.empty()) {
            v.booleans.assign(s.rows.begin(), s.rows.begin() + std::ptrdiff_t(rows_));
        } else {
            ExpressionError inside;
            const auto e = tables::parseExpression(s.expression, table_, &inside);
            auto computed = e ? Evaluator(*e, table_, !checking_, subsets_, &inside).run() : std::nullopt;
            if (!computed) return fail(n, "in the subset '" + s.name + "': " + inside.message);
            v = std::move(*computed);
            if (v.single) v.booleans.assign(rows_, v.booleans[0]);
            v.single = v.python = false;
        }
        *out = v;
        subsets_->emplace(n.text, std::move(v));
        return true;
    }

    bool region(const ExpressionNode& n, Value x, Value y, Value* out) {
        for (const Value* v : {&x, &y})
            if (!isNumeric(v->type)) return fail(n, std::string("a region is of numbers, not ") + described(v->type));
        *out = resultOf(Type::Boolean, x, y);
        out->python = false;
        each(converted<double>(std::move(x)), x.single, converted<double>(std::move(y)), y.single, &out->booleans,
             [&n](double px, double py) { return tables::isInside(n.points, px, py); });
        return true;
    }

    // --- NumPy's functions

    bool doesNotTake(const ExpressionNode& n, const Value& a) { return fail(n, "np." + n.text + " does not work with " + described(a.type)); }

    // f of each value of a
    template <typename T, typename R, typename F> static void map(const std::vector<T>& a, std::vector<R>* out, F f) {
        out->resize(a.size());
        for (std::size_t i = 0; i < a.size(); ++i) (*out)[i] = R(f(a[i]));
    }

    bool function(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        const std::string& name = n.text;
        if (name == "where") return where(n, std::move(a), out);
        if (name == "clip") return clip(n, std::move(a), out);
        if (name == "minimum" || name == "maximum") return extreme(n, std::move(a), out);
        for (std::size_t i = 0; i < (name == "round" ? 1 : a.size()); ++i)
            if (!isNumeric(a[i].type) && !(name == "isnan" || name == "isfinite" || name == "isinf")) return doesNotTake(n, a[i]);
        if (a[0].type == Type::Text) return doesNotTake(n, a[0]);
        if (a.size() == 2 && name != "round") {  // arctan2, hypot
            if (a[0].type == Type::Boolean && a[1].type == Type::Boolean) return doesNotTake(n, a[0]);  // (float16)
            *out = resultOf(Type::Real, a[0], a[1]);
            out->python = false;
            const std::vector<double> x = converted<double>(std::move(a[0])), y = converted<double>(std::move(a[1]));
            const bool angle = name == "arctan2";
            each(x, a[0].single, y, a[1].single, &out->reals, [angle](double p, double q) { return angle ? std::atan2(p, q) : std::hypot(p, q); });
            return true;
        }
        std::int64_t decimals = 0;
        if (a.size() == 2) {
            if (!a[1].python || a[1].type != Type::Integer) return fail(e_[n.arguments[1]], "np.round takes a whole number of decimals, written as it is");
            decimals = a[1].integers[0];
        }
        return ofOne(n, std::move(a[0]), decimals, out);
    }

    bool ofOne(const ExpressionNode& n, Value a, std::int64_t decimals, Value* out) {
        const std::string& name = n.text;
        const double power = tables::powerOfTen(decimals < 0 ? tables::wrappedDifference(0, decimals) : decimals);
        a.python = false;  // (the result is NumPy's, also of a literal)
        if (name == "isnan" || name == "isfinite" || name == "isinf") {
            std::vector<std::uint8_t> answers;
            if (a.type == Type::Real) {
                if (name == "isnan") map(a.reals, &answers, [](double v) { return std::isnan(v); });
                else if (name == "isinf") map(a.reals, &answers, [](double v) { return std::isinf(v); });
                else map(a.reals, &answers, [](double v) { return std::isfinite(v); });
            } else {
                answers.assign(a.single ? 1 : rows_, name == "isfinite");
            }
            *out = Value();
            out->type = Type::Boolean;
            out->single = a.single;
            out->booleans = std::move(answers);
            out->missing = std::move(a.missing);
            return true;
        }
        const bool same = name == "floor" || name == "ceil" || name == "trunc";  // (of whole numbers and conditions)
        if (a.type != Type::Real && (same || name == "abs" || name == "square" || name == "sign" || name == "round")) {
            if (a.type == Type::Boolean && !same && name != "abs") return doesNotTake(n, a);  // (int8, float16, or no such function)
            for (std::int64_t& v : a.integers) {
                if (name == "abs" && v < 0) v = tables::wrappedDifference(0, v);
                if (name == "square") v = tables::wrappedProduct(v, v);
                if (name == "sign") v = tables::signOf(v);
                if (name == "round") v = tables::rounded(v, decimals < 0, power);
            }
            *out = std::move(a);
            return true;
        }
        if (a.type == Type::Boolean) return doesNotTake(n, a);  // (float16)
        out->type = Type::Real;
        out->single = a.single;
        out->missing = std::move(a.missing);
        const std::vector<double> x = converted<double>(std::move(a));
        if (name == "square") map(x, &out->reals, [](double v) { return v * v; });
        else if (name == "sign") map(x, &out->reals, tables::signOf<double>);
        else if (name == "round") map(x, &out->reals, [decimals, power](double v) { return tables::rounded(v, decimals < 0, power); });
        else if (name == "floor") map(x, &out->reals, [](double v) { return std::floor(v); });
        else if (name == "ceil") map(x, &out->reals, [](double v) { return std::ceil(v); });
        else if (name == "trunc") map(x, &out->reals, [](double v) { return std::trunc(v); });
        else if (name == "arccosh") map(x, &out->reals, [](double v) { return std::acosh(v); });
        else map(x, &out->reals, support::numpyFunction(name));
        return true;
    }

    // The type that values of these two become together; false when there is none
    static bool commonType(Type a, Type b, Type* out) {
        if (a == b) return *out = a, true;
        if (!isNumeric(a) || !isNumeric(b)) return false;
        return *out = a == Type::Real || b == Type::Real ? Type::Real : Type::Integer, true;
    }

    // np.minimum and np.maximum
    bool extreme(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        Type type = Type::Real;
        if (!commonType(a[0].type, a[1].type, &type)) return fail(n, "np." + n.text + " does not work with " + described(a[0].type) + " and " + described(a[1].type));
        if (type == Type::Text) return doesNotTake(n, a[0]);
        *out = resultOf(type, a[0], a[1]);
        out->python = false;
        const auto apply = [&](const auto& x, const auto& y, auto* values) {
            using T = std::decay_t<decltype(x[0])>;
            each(x, a[0].single, y, a[1].single, values, n.text == "minimum" ? tables::minimumOf<T> : tables::maximumOf<T>);
            return true;
        };
        if (type == Type::Real) return apply(converted<double>(std::move(a[0])), converted<double>(std::move(a[1])), &out->reals);
        if (type == Type::Boolean) return apply(a[0].booleans, a[1].booleans, &out->booleans);
        return apply(converted<std::int64_t>(std::move(a[0])), converted<std::int64_t>(std::move(a[1])), &out->integers);
    }

    // np.clip(x, low, high)
    bool clip(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        Type type = Type::Real;
        for (const Value& v : a)
            if (!isNumeric(v.type)) return doesNotTake(n, v);
        commonType(a[0].type, a[1].type, &type);
        commonType(type, a[2].type, &type);
        // between two numbers a value equal to one of them stays as it is (-0.0 beside 0.0); between columns it is the bound
        const bool fixed = a[1].single && a[2].single;
        *out = resultOf(type, a[0], a[1]);
        Value bounds = resultOf(type, *out, a[2]);
        *out = std::move(bounds);
        out->python = false;
        const auto apply = [&](const auto& x, const auto& low, const auto& high, auto* values) {
            using T = std::decay_t<decltype(x[0])>;
            values->resize(out->single ? 1 : rows_);
            for (std::size_t i = 0; i < values->size(); ++i) {
                const T v = x[a[0].single ? 0 : i], p = low[a[1].single ? 0 : i], q = high[a[2].single ? 0 : i];
                if (fixed && p == p && q == q) (*values)[i] = v < p ? std::min(p, q) : v > q ? q : v;
                else (*values)[i] = tables::minimumOf<T>(tables::maximumOf<T>(v, p), q);
            }
            return true;
        };
        if (type == Type::Real) return apply(converted<double>(std::move(a[0])), converted<double>(std::move(a[1])), converted<double>(std::move(a[2])), &out->reals);
        if (type == Type::Boolean) return apply(a[0].booleans, a[1].booleans, a[2].booleans, &out->booleans);
        using I = std::int64_t;
        return apply(converted<I>(std::move(a[0])), converted<I>(std::move(a[1])), converted<I>(std::move(a[2])), &out->integers);
    }

    // np.where(condition, x, y): a row is missing when its condition is, or the value chosen
    bool where(const ExpressionNode& n, std::vector<Value> a, Value* out) {
        Type type = Type::Real;
        if (a[0].type != Type::Boolean) return fail(e_[n.arguments[0]], std::string("np.where takes a condition here, not ") + described(a[0].type));
        if (!commonType(a[1].type, a[2].type, &type))
            return fail(n, std::string("np.where cannot make one column of ") + described(a[1].type) + " and " + described(a[2].type));
        *out = Value();
        out->type = type;
        out->single = a[0].single && a[1].single && a[2].single;
        const std::size_t size = out->single ? 1 : rows_;
        const auto chosen = [&](std::size_t i) { return a[0].booleans[a[0].single ? 0 : i] ? 1 : 2; };
        if (!a[0].missing.empty() || !a[1].missing.empty() || !a[2].missing.empty()) {
            const auto isMissing = [&](const Value& v, std::size_t i) { return !v.missing.empty() && v.missing[v.single ? 0 : i]; };
            out->missing.resize(size);
            for (std::size_t i = 0; i < size; ++i) out->missing[i] = isMissing(a[0], i) || isMissing(a[chosen(i)], i);
        }
        const auto choose = [&](const auto& x, const auto& y, auto* values) {
            values->resize(size);
            for (std::size_t i = 0; i < size; ++i) (*values)[i] = chosen(i) == 1 ? x[a[1].single ? 0 : i] : y[a[2].single ? 0 : i];
            return true;
        };
        switch (type) {
        case Type::Real: return choose(converted<double>(std::move(a[1])), converted<double>(std::move(a[2])), &out->reals);
        case Type::Boolean: return choose(a[1].booleans, a[2].booleans, &out->booleans);
        case Type::Text: return choose(a[1].texts, a[2].texts, &out->texts);
        default: return choose(converted<std::int64_t>(std::move(a[1])), converted<std::int64_t>(std::move(a[2])), &out->integers);
        }
    }

    // Python's own arithmetic, of literals: exact whole numbers (True is 1), and errors where NumPy goes on
    bool pythonArithmetic(const ExpressionNode& n, const Value& a, const Value& b, Value* out) {
        const bool whole = a.type != Type::Real && b.type != Type::Real;
        *out = literal(whole ? Type::Integer : Type::Real);
        const bool divides = n.kind == Kind::Divide || n.kind == Kind::FloorDivide || n.kind == Kind::Modulo;
        const double x = converted<double>(a)[0], y = converted<double>(b)[0];
        if (divides && y == 0) return fail(n, "division by zero");
        std::string why;
        if (whole) {
            const std::int64_t p = converted<std::int64_t>(a)[0], q = converted<std::int64_t>(b)[0];
            std::int64_t r = 0;
            bool overflows = false;
            switch (n.kind) {
            case Kind::Add: overflows = __builtin_add_overflow(p, q, &r); break;
            case Kind::Subtract: overflows = __builtin_sub_overflow(p, q, &r); break;
            case Kind::Multiply: overflows = __builtin_mul_overflow(p, q, &r); break;
            case Kind::FloorDivide:
                overflows = q == -1 && __builtin_sub_overflow(std::int64_t(0), p, &r);
                r = tables::floorDivide(p, q);
                break;
            case Kind::Modulo: r = tables::floorRemainder(p, q); break;
            case Kind::Divide:
                // (exact as doubles, so that the quotient is the nearest one, as Python's)
                for (const std::int64_t v : {p, q})
                    if (v > kExact || v < -kExact) return fail(n, "write these whole numbers as real ones to divide them");
                *out = literal(Type::Real);
                out->reals = {x / y};
                return true;
            default:
                if (q < 0) {
                    *out = literal(Type::Real);
                    out->reals.resize(1);
                    if (p == 0) return fail(n, "division by zero");
                    return support::pythonFloatPower(x, y, &out->reals[0], &why) || fail(n, why);
                }
                r = 1;
                // (0, 1 and -1 stay small; of any other, 64 factors are too many)
                for (std::int64_t k = p >= -1 && p <= 1 ? q % 2 + (q > 0 ? 2 : 0) : q; k > 0 && !overflows; --k) overflows = __builtin_mul_overflow(r, p, &r);
                break;
            }
            if (overflows) return tooLarge(n);
            out->integers = {r};
            return true;
        }
        double r = 0;
        switch (n.kind) {
        case Kind::Add: r = x + y; break;
        case Kind::Subtract: r = x - y; break;
        case Kind::Multiply: r = x * y; break;
        case Kind::Divide: r = x / y; break;
        case Kind::FloorDivide: r = tables::floorDivide(x, y); break;
        case Kind::Modulo: r = tables::floorRemainder(x, y); break;
        default:
            if (!support::pythonFloatPower(x, y, &r, &why)) return fail(n, why);
        }
        out->reals = {r};
        return true;
    }
};

std::optional<Value> evaluated(std::string_view text, const Table& table, bool values, ExpressionError* error) {
    const support::CLocale numbersWithPoints;
    const auto e = tables::parseExpression(text, table, error);
    SubsetValues subsets;
    return e ? Evaluator(*e, table, values, &subsets, error).run() : std::nullopt;
}

}  // namespace

std::optional<std::vector<tables::PartValue>> tables::checkParts(const Expression& e, const Table& table, ExpressionError* error) {
    std::vector<PartValue> parts;
    SubsetValues subsets;
    return Evaluator(e, table, false, &subsets, error).run(&parts) ? std::optional(std::move(parts)) : std::nullopt;
}

std::optional<Column> evaluateExpression(std::string_view text, const Table& table, ExpressionError* error) {
    const auto v = evaluated(text, table, true, error);
    if (!v) return std::nullopt;
    Column out(v->type);
    for (std::size_t row = 0; row < table.rows(); ++row) {
        const std::size_t i = v->single ? 0 : row;
        if (!v->missing.empty() && v->missing[i]) out.appendMissing();
        else if (v->type == Type::Integer) out.appendInteger(v->integers[i]);
        else if (v->type == Type::Real) out.appendReal(v->reals[i]);
        else if (v->type == Type::Boolean) out.appendBoolean(v->booleans[i]);
        else if (v->type == Type::Text) out.appendText(v->texts[i]);
        else out.appendTime(v->integers[i]);
    }
    return out;
}

std::optional<std::vector<bool>> subsetRows(const Table& table, std::string_view condition, ExpressionError* error) {
    const auto v = evaluated(condition, table, true, error);
    if (!v) return std::nullopt;
    if (v->type != Type::Boolean) return *error = {std::string("a subset needs a condition, not ") + described(v->type), 0, condition.size()}, std::nullopt;
    std::vector<bool> rows(table.rows());
    for (std::size_t row = 0; row < rows.size(); ++row) {
        const std::size_t i = v->single ? 0 : row;
        rows[row] = v->booleans[i] && (v->missing.empty() || !v->missing[i]);
    }
    return rows;
}

std::optional<ColumnType> checkExpression(std::string_view text, const Table& table, ExpressionError* error) {
    const auto v = evaluated(text, table, false, error);
    return v ? std::optional(v->type) : std::nullopt;
}

}  // namespace calculate_plot
