#include "tables/expression.hpp"

#include "support/pyformat.hpp"

#include "support/pyparse.hpp"
#include "tables/values.hpp"

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <iterator>
#include <limits>

namespace calculate_plot {

namespace tables {

namespace {

using Kind = ExpressionNode::Kind;

struct Function {
    const char* name;
    int fewest, most;  // arguments
    const char* arguments;
};
const Function kFunctions[] = {
    {"abs", 1, 1, "x"},      {"sqrt", 1, 1, "x"},     {"square", 1, 1, "x"},   {"cbrt", 1, 1, "x"},     {"exp", 1, 1, "x"},
    {"exp2", 1, 1, "x"},     {"expm1", 1, 1, "x"},    {"log", 1, 1, "x"},      {"log2", 1, 1, "x"},     {"log10", 1, 1, "x"},
    {"log1p", 1, 1, "x"},    {"sin", 1, 1, "x"},      {"cos", 1, 1, "x"},      {"tan", 1, 1, "x"},      {"arcsin", 1, 1, "x"},
    {"arccos", 1, 1, "x"},   {"arctan", 1, 1, "x"},   {"arctan2", 2, 2, "y, x"}, {"hypot", 2, 2, "x, y"}, {"sinh", 1, 1, "x"},
    {"cosh", 1, 1, "x"},     {"arcsinh", 1, 1, "x"},  {"arccosh", 1, 1, "x"},  {"arctanh", 1, 1, "x"},  {"deg2rad", 1, 1, "x"},
    {"rad2deg", 1, 1, "x"},  {"radians", 1, 1, "x"},  {"degrees", 1, 1, "x"},  {"floor", 1, 1, "x"},    {"ceil", 1, 1, "x"},
    {"trunc", 1, 1, "x"},    {"round", 1, 2, "x, decimals"}, {"sign", 1, 1, "x"}, {"isnan", 1, 1, "x"}, {"isfinite", 1, 1, "x"},
    {"isinf", 1, 1, "x"},    {"minimum", 2, 2, "x, y"}, {"maximum", 2, 2, "x, y"}, {"clip", 3, 3, "x, minimum, maximum"},
    {"where", 3, 3, "condition, x, y"},
};
const Function* functionNamed(std::string_view name) {
    const auto f = std::find_if(std::begin(kFunctions), std::end(kFunctions), [&](const Function& g) { return name == g.name; });
    return f == std::end(kFunctions) ? nullptr : f;
}

struct Constant {
    const char* name;
    double value;
};
const Constant kConstants[] = {
    {"pi", M_PI}, {"e", M_E}, {"nan", std::numeric_limits<double>::quiet_NaN()}, {"inf", std::numeric_limits<double>::infinity()}};
const Constant* constantNamed(std::string_view name) {
    const auto c = std::find_if(std::begin(kConstants), std::end(kConstants), [&](const Constant& k) { return name == k.name; });
    return c == std::end(kConstants) ? nullptr : c;
}

bool isDigit(char c) { return c >= '0' && c <= '9'; }
bool isWordCharacter(char c) {
    return isDigit(c) || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' || static_cast<unsigned char>(c) >= 0x80;
}

}  // namespace

bool isReserved(std::string_view word) {
    return support::isPythonKeyword(word) || word == "col" || word == "index" || word == "np";
}

bool isPlainName(std::string_view name) {
    return !name.empty() && !isDigit(name[0]) && !isReserved(name) &&
           std::all_of(name.begin(), name.end(), [](char c) { return isWordCharacter(c) && static_cast<unsigned char>(c) < 0x80; });
}

namespace {

// col("name")
std::string quotedColumn(std::string_view name) {
    std::string out = "col(\"";
    for (const char c : name) {
        if (c == '\\' || c == '"') out += '\\';
        if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out + "\")";
}

struct Token {
    enum class Kind { End, Word, Integer, Real, Text, Sign, Bad } kind = Kind::End;  // (Bad: the error is set)
    std::size_t begin = 0, end = 0;
    std::string_view source;
    std::string text;  // of a Text, its escapes resolved
    std::int64_t integer = 0;
    double real = 0;
};

// How tightly the operators bind, loosest first, as in Python
enum Level { kOr = 1, kAnd, kNot, kComparison, kMaskOr, kMaskAnd, kSum, kProduct, kUnary };

struct Operator {
    const char* source;
    Kind kind;
    Level level;
};
const Operator kOperators[] = {
    {"or", Kind::Or, kOr}, {"and", Kind::And, kAnd},
    {"<", Kind::Less, kComparison}, {"<=", Kind::LessEqual, kComparison}, {">", Kind::Greater, kComparison},
    {">=", Kind::GreaterEqual, kComparison}, {"==", Kind::Equal, kComparison}, {"!=", Kind::NotEqual, kComparison},
    {"|", Kind::Or, kMaskOr}, {"&", Kind::And, kMaskAnd},
    {"+", Kind::Add, kSum}, {"-", Kind::Subtract, kSum},
    {"*", Kind::Multiply, kProduct}, {"/", Kind::Divide, kProduct}, {"//", Kind::FloorDivide, kProduct}, {"%", Kind::Modulo, kProduct},
};

class Parser {
public:
    Parser(std::string_view text, const Table& table, ExpressionError* error) : s_(text), table_(table), error_(error) {}

    std::optional<Expression> parse() {
        next();
        if (token_.kind == Token::Kind::End) return fail("the expression is empty", token_.begin, token_.end), std::nullopt;
        const Part whole = expression(kOr);
        if (whole.node >= 0 && token_.kind != Token::Kind::End) unexpected();
        if (failed_) return std::nullopt;
        return std::move(nodes_);
    }

private:
    // A part of the text and its node (-1: refused). The place includes the parentheses around it, the node's does not.
    struct Part {
        int node = -1;
        std::size_t begin = 0, end = 0;
        bool bareMask = false;  // a & b or a | b, without parentheses
    };

    std::string_view s_;
    const Table& table_;
    ExpressionError* error_;
    bool failed_ = false;
    Token token_;  // the next one, not used yet
    std::size_t at_ = 0;  // after it
    int depth_ = 0;
    Expression nodes_;

    Part fail(const std::string& message, std::size_t begin, std::size_t end) {
        if (!failed_) *error_ = {message, begin, end};  // (the first error is the one to tell)
        failed_ = true;
        return {};
    }

    Part unexpected() {
        if (token_.kind == Token::Kind::End) return fail("something is missing here", token_.begin, token_.end);
        std::string message = "unexpected '" + std::string(token_.source) + "'";
        if (token_.source == "=") message += "; to compare, write ==";
        if (token_.source == "^") message += "; for a power, write **";
        return fail(message, token_.begin, token_.end);
    }

    bool isSign(std::string_view sign) const { return token_.kind == Token::Kind::Sign && token_.source == sign; }
    bool isWord(std::string_view word) const { return token_.kind == Token::Kind::Word && token_.source == word; }

    // --- Tokens

    void next() {
        while (at_ < s_.size() && (s_[at_] == ' ' || s_[at_] == '\t')) ++at_;
        token_ = {};
        token_.begin = at_;
        if (at_ < s_.size()) {
            const char c = s_[at_];
            if (isDigit(c) || (c == '.' && at_ + 1 < s_.size() && isDigit(s_[at_ + 1]))) token_.kind = number();
            else if (c == '\'' || c == '"') token_.kind = quoted();
            else if (isWordCharacter(c)) token_.kind = word();
            else if (c == '\n' || c == '\r') bad("the expression must be on one line", at_, at_ + 1);
            else token_.kind = Token::Kind::Sign, at_ += signLength();
        }
        token_.end = at_;
        token_.source = s_.substr(token_.begin, at_ - token_.begin);
    }

    Token::Kind bad(const std::string& message, std::size_t begin, std::size_t end) {
        fail(message, begin, end);
        return token_.kind = Token::Kind::Bad;
    }

    std::size_t signLength() const {
        for (const std::string_view two : {"**", "//", "<=", ">=", "==", "!="})
            if (s_.substr(at_, 2) == two) return 2;
        return 1;
    }

    Token::Kind word() {
        const std::size_t begin = at_;
        while (at_ < s_.size() && isWordCharacter(s_[at_])) ++at_;
        // a sign such as the multiplication cross is no word, though it is not ASCII either: only a column's name may be
        const std::string_view found = s_.substr(begin, at_ - begin);
        if (static_cast<unsigned char>(found[0]) < 0x80 || table_.column(found)) return Token::Kind::Word;
        at_ = begin + 1;
        while (at_ < s_.size() && (static_cast<unsigned char>(s_[at_]) & 0xc0) == 0x80) ++at_;
        return Token::Kind::Sign;
    }

    Token::Kind number() {
        const std::size_t begin = at_;
        std::string plain;  // without the underscores
        const auto digits = [&] {
            const std::size_t from = at_;
            const auto isDigitAt = [&](std::size_t i) { return i < s_.size() && isDigit(s_[i]); };
            while (isDigitAt(at_) || (at_ > from && at_ < s_.size() && s_[at_] == '_' && s_[at_ - 1] != '_' && isDigitAt(at_ + 1))) {
                if (s_[at_] != '_') plain += s_[at_];
                ++at_;
            }
            return at_ > from;
        };
        bool whole = true, valid = true;
        digits();
        if (at_ < s_.size() && s_[at_] == '.') {
            whole = false;
            plain += s_[at_++];
            digits();
        }
        if (at_ < s_.size() && (s_[at_] == 'e' || s_[at_] == 'E')) {
            whole = false;
            plain += s_[at_++];
            if (at_ < s_.size() && (s_[at_] == '+' || s_[at_] == '-')) plain += s_[at_++];
            valid = digits();
        }
        while (at_ < s_.size() && (isWordCharacter(s_[at_]) || s_[at_] == '.')) ++at_, valid = false;
        if (whole && plain[0] == '0' && plain.find_first_not_of('0') != std::string::npos) valid = false;
        if (!valid) return bad("this is not a number as Python writes it", begin, at_);
        if (whole) {
            if (!readInteger(plain, &token_.integer)) return bad("this whole number needs more than 64 bits", begin, at_);
            return Token::Kind::Integer;
        }
        token_.real = *support::pythonFloat(plain);
        return Token::Kind::Real;
    }

    Token::Kind quoted() {
        const std::size_t begin = at_;
        const char quote = s_[at_++];
        for (; at_ < s_.size() && s_[at_] != quote; ++at_) {
            char c = s_[at_];
            if (c == '\n' || c == '\r') return bad("the expression must be on one line", at_, at_ + 1);
            if (c == '\\' && at_ + 1 < s_.size()) {
                static const std::string_view kEscapes = "\\'\"nrt", kMeanings = "\\'\"\n\r\t";
                const std::size_t which = kEscapes.find(s_[++at_]);
                if (which == std::string_view::npos) return bad("only \\\\, \\', \\\", \\n, \\r and \\t are supported in a text", at_ - 1, at_);
                c = kMeanings[which];
            }
            token_.text += c;
        }
        if (at_ == s_.size()) return bad("this text is not closed", begin, at_);
        ++at_;
        return Token::Kind::Text;
    }

    // --- Grammar

    Part add(Kind kind, std::vector<int> arguments, std::size_t begin, std::size_t end) {
        ExpressionNode n;
        n.kind = kind;
        n.arguments = std::move(arguments);
        n.begin = begin;
        n.end = end;
        nodes_.push_back(std::move(n));
        return {int(nodes_.size()) - 1, begin, end, false};
    }

    // What binds at least as tightly as `level`
    Part expression(int level) {
        if (depth_ >= 100) return fail("the expression is nested too deeply", token_.begin, token_.end);
        ++depth_;
        Part left = prefixed(level);
        while (left.node >= 0) {
            const Operator* op = binaryOperator();
            if (!op || op->level < level) break;
            left = op->level == kComparison ? comparison(left) : binary(left, *op);
        }
        --depth_;
        return left;
    }

    const Operator* binaryOperator() const {
        if (token_.kind != Token::Kind::Sign && token_.kind != Token::Kind::Word) return nullptr;
        const auto op = std::find_if(std::begin(kOperators), std::end(kOperators), [&](const Operator& o) { return token_.source == o.source; });
        return op == std::end(kOperators) ? nullptr : op;
    }

    Part prefixed(int level) {
        const std::size_t begin = token_.begin;
        const bool isNot = level <= kNot && isWord("not");
        if (isNot || isSign("-") || isSign("+") || isSign("~")) {
            const Kind kind = isSign("-") ? Kind::Negate : isSign("+") ? Kind::Plus : Kind::Not;
            next();
            const Part operand = expression(isNot ? kNot : kUnary);
            if (operand.node < 0) return operand;
            const Part out = add(kind, {operand.node}, begin, operand.end);
            nodes_.back().ofConditions = isNot;
            return out;
        }
        const Part base = primary();
        if (base.node < 0 || !isSign("**")) return base;
        next();
        const Part exponent = expression(kUnary);  // (2 ** 3 ** 2 is 2 ** (3 ** 2))
        return exponent.node < 0 ? exponent : add(Kind::Power, {base.node, exponent.node}, base.begin, exponent.end);
    }

    Part binary(const Part& first, const Operator& op) {
        std::vector<int> operands = {first.node};
        Part last;
        do {
            next();
            last = expression(op.level + 1);
            if (last.node < 0) return last;
            operands.push_back(last.node);
        } while (op.level <= kAnd && isWord(op.source));  // (a and b and c is one)
        Part out = add(op.kind, std::move(operands), first.begin, last.end);
        nodes_.back().ofConditions = op.level <= kAnd;
        out.bareMask = op.level == kMaskOr || op.level == kMaskAnd;
        return out;
    }

    // a < b, or a < b < c, which is (a < b) & (b < c)
    Part comparison(const Part& first) {
        std::vector<Kind> kinds;
        std::vector<Part> operands = {first};
        for (const Operator* op = binaryOperator();; op = binaryOperator()) {
            const Part& last = operands.back();
            if (last.bareMask) return fail("put each comparison in parentheses: & and | are read before it", last.begin, last.end);
            if (!op || op->level != kComparison) break;
            kinds.push_back(op->kind);
            next();
            operands.push_back(expression(kComparison + 1));
            if (operands.back().node < 0) return {};
        }
        std::vector<int> pairs;
        Part out;
        for (std::size_t i = 0; i < kinds.size(); ++i) {
            out = add(kinds[i], {operands[i].node, operands[i + 1].node}, first.begin, operands.back().end);
            pairs.push_back(out.node);
        }
        return pairs.size() == 1 ? out : add(Kind::And, std::move(pairs), first.begin, operands.back().end);
    }

    Part primary() {
        const Token t = token_;
        if (t.kind == Token::Kind::Word) return word(t);
        if (isSign("(")) {
            next();
            Part inside = expression(kOr);
            if (inside.node < 0) return inside;
            inside.begin = t.begin;
            inside.end = token_.end;
            inside.bareMask = false;
            return close(t.begin) ? inside : Part();
        }
        if (t.kind != Token::Kind::Integer && t.kind != Token::Kind::Real && t.kind != Token::Kind::Text) return unexpected();
        next();
        const Part out = add(t.kind == Token::Kind::Integer ? Kind::Integer : t.kind == Token::Kind::Real ? Kind::Real : Kind::Text, {}, t.begin, t.end);
        nodes_.back().integer = t.integer;
        nodes_.back().real = t.real;
        nodes_.back().text = t.text;
        return out;
    }

    // The ')' of the '(' at `open`
    bool close(std::size_t open) {
        if (token_.kind == Token::Kind::End) return fail("this '(' is not closed", open, open + 1), false;
        if (!isSign(")")) return unexpected(), false;
        next();
        return !failed_;
    }

    Part word(const Token& t) {
        if (t.source == "np") return numpy(t);
        if (t.source == "col") return quotedName(t);
        if (t.source == "Path" && s_.find_first_not_of(" \t", at_) != s_.npos && s_[s_.find_first_not_of(" \t", at_)] == '(') return region(t);
        if (!isReserved(t.source) && !table_.column(t.source) && table_.subset(t.source)) {
            next();
            const Part out = add(Kind::Subset, {}, t.begin, t.end);
            nodes_.back().text = t.source;
            return out;
        }
        const bool isColumn = !isReserved(t.source);
        if (!isColumn && t.source != "index" && t.source != "True" && t.source != "False") return unexpected();
        if (isColumn && !table_.column(t.source)) {
            if (functionNamed(t.source) || constantNamed(t.source)) return fail("write np." + std::string(t.source), t.begin, t.end);
            return noColumn(std::string(t.source), t);
        }
        if (isColumn && !isPlainName(t.source)) return fail("write this column as " + quotedColumn(t.source), t.begin, t.end);
        next();
        const Part out = add(isColumn ? Kind::Column : t.source == "index" ? Kind::Index : Kind::Boolean, {}, t.begin, t.end);
        if (isColumn) nodes_.back().text = t.source;
        nodes_.back().boolean = t.source == "True";
        return out;
    }

    Part noColumn(const std::string& name, const Token& t) {
        const auto lower = [](std::string s) {
            for (char& c : s)
                if (c >= 'A' && c <= 'Z') c = char(c - 'A' + 'a');
            return s;
        };
        std::string message = "there is no column '" + name + "'";
        for (const std::string& other : table_.columnNames())
            if (lower(other) == lower(name)) return fail(message + "; there is '" + other + "'", t.begin, t.end);
        return fail(message, t.begin, t.end);
    }

    // col("name")
    Part quotedName(const Token& t) {
        next();
        const std::size_t open = token_.begin;
        if (!isSign("(")) return fail("col needs the name of a column: col(\"name\")", t.begin, t.end);
        next();
        const Token name = token_;
        if (name.kind != Token::Kind::Text) return fail("col needs the name of a column: col(\"name\")", t.begin, name.end);
        if (!table_.column(name.text)) return noColumn(name.text, name);
        next();
        if (isSign(",")) next();
        const std::size_t end = token_.end;
        if (!close(open)) return {};
        const Part out = add(Kind::Column, {}, t.begin, end);
        nodes_.back().text = name.text;
        return out;
    }

    // The next tokens, which must be these
    bool take(std::initializer_list<std::string_view> tokens) {
        for (const std::string_view expected : tokens) {
            if ((token_.kind != Token::Kind::Sign && token_.kind != Token::Kind::Word) || token_.source != expected) return unexpected(), false;
            next();
        }
        return !failed_;
    }

    // One coordinate of a region's point: a number, perhaps with a sign
    bool coordinate(std::vector<double>* points) {
        const bool negative = isSign("-");
        if (negative || isSign("+")) next();
        if (token_.kind != Token::Kind::Integer && token_.kind != Token::Kind::Real) return unexpected(), false;
        const double v = token_.kind == Token::Kind::Integer ? double(token_.integer) : token_.real;
        if (std::isinf(v)) return fail("a region's points must be finite", token_.begin, token_.end), false;
        points->push_back(negative ? -v : v);
        next();
        return !failed_;
    }

    // Path([(0, 0), (1, 0), (1, 1)]).contains_points(np.column_stack((x, y)))
    Part region(const Token& t) {
        std::vector<double> points;
        if (!take({"Path", "(", "["})) return {};
        while (points.empty() || !isSign("]")) {
            if (!take({"("}) || !coordinate(&points) || !take({","}) || !coordinate(&points) || !take({")"})) return {};
            if (!isSign(",")) break;
            next();
        }
        if (!take({"]", ")", ".", "contains_points", "(", "np", ".", "column_stack", "(", "("})) return {};
        const Part x = expression(kOr);
        if (x.node < 0 || !take({","})) return {};
        const Part y = expression(kOr);
        if (y.node < 0 || !take({")", ")"})) return {};
        const std::size_t end = token_.end;
        if (!take({")"})) return {};
        if (points.size() < 6) return fail("a region needs at least three points", t.begin, end);
        const Part out = add(Kind::Region, {x.node, y.node}, t.begin, end);
        nodes_.back().points = std::move(points);
        return out;
    }

    // np.pi, np.sqrt(x)
    Part numpy(const Token& t) {
        next();
        if (isSign(".")) next();
        else return fail("np needs one of its functions or constants, as in np.sqrt(x)", t.begin, t.end);
        if (token_.kind != Token::Kind::Word) return unexpected();
        const std::string name(token_.source);
        const std::size_t end = token_.end;
        next();
        if (const Constant* c = constantNamed(name)) {
            const Part out = add(Kind::Real, {}, t.begin, end);
            nodes_.back().real = c->value;
            return out;
        }
        const Function* f = functionNamed(name);
        if (!f) return fail("np." + name + " is not supported", t.begin, end);
        const std::string form = "np." + name + "(" + f->arguments + ")";
        if (!isSign("(")) return fail("np." + name + " needs its argument" + (f->most > 1 ? "s" : "") + " in parentheses: " + form, t.begin, end);
        const std::size_t open = token_.begin;
        next();
        std::vector<int> arguments;
        while (arguments.empty() || !isSign(")")) {
            const Part argument = expression(kOr);
            if (argument.node < 0) return argument;
            arguments.push_back(argument.node);
            if (!isSign(",")) break;
            next();
        }
        const std::size_t close = token_.end;
        if (!this->close(open)) return {};
        if (int(arguments.size()) < f->fewest || int(arguments.size()) > f->most)
            return fail("np." + name + " takes other arguments: " + form, t.begin, close);
        const Part out = add(Kind::Function, std::move(arguments), t.begin, close);
        nodes_.back().text = name;
        return out;
    }
};

}  // namespace

std::optional<Expression> parseExpression(std::string_view text, const Table& table, ExpressionError* error) {
    return Parser(text, table, error).parse();
}

std::string writtenName(std::string_view name) { return isPlainName(name) ? std::string(name) : quotedColumn(name); }

std::vector<std::string> namesIn(std::string_view text, const Table& table) {
    std::vector<std::string> names;
    ExpressionError ignored;
    const auto e = parseExpression(text, table, &ignored);
    if (!e) return names;
    for (const ExpressionNode& n : *e)
        if ((n.kind == Kind::Column || n.kind == Kind::Subset) && std::find(names.begin(), names.end(), n.text) == names.end()) names.push_back(n.text);
    return names;
}

namespace {

std::string withRenamed(Kind kind, std::string_view text, const Table& table, std::string_view from, std::string_view to) {
    ExpressionError ignored;
    const auto e = parseExpression(text, table, &ignored);
    std::string out;
    std::size_t done = 0;
    if (e)
        for (const ExpressionNode& n : *e) {  // (the names are in the order of the text: each is added as it is read)
            if (n.kind != kind || n.text != from) continue;
            out.append(text.substr(done, n.begin - done)).append(writtenName(to));
            done = n.end;
        }
    return out.append(text.substr(done));
}

}  // namespace

std::string withColumnRenamed(std::string_view text, const Table& table, std::string_view from, std::string_view to) {
    return withRenamed(Kind::Column, text, table, from, to);
}

std::string withSubsetRenamed(std::string_view text, const Table& table, std::string_view from, std::string_view to) {
    return withRenamed(Kind::Subset, text, table, from, to);
}

}  // namespace tables

std::vector<ExpressionName> expressionNames(const Table& table) {
    using NameKind = ExpressionName::Kind;
    std::vector<ExpressionName> names;
    for (const std::string& c : table.columnNames()) names.push_back({NameKind::Column, tables::writtenName(c), ""});
    for (const std::string& s : table.subsetNames()) names.push_back({NameKind::Subset, s, ""});
    names.push_back({NameKind::Constant, "index", ""});
    for (const auto& c : tables::kConstants) names.push_back({NameKind::Constant, std::string("np.") + c.name, ""});
    for (const auto& f : tables::kFunctions) names.push_back({NameKind::Function, std::string("np.") + f.name, f.arguments});
    return names;
}

}  // namespace calculate_plot
