// The parsing of expressions over a table's columns, against Python's parser (tests/oracle/expression_syntax.json,
// written by tools/oracle/make_expression_syntax_oracle.py).
#include "support/json.hpp"
#include "tables/expression.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cinttypes>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

using namespace calculate_plot;
using tables::Expression;
using tables::ExpressionNode;
using tables::parseExpression;

namespace {

Table tableWith(const std::vector<std::string>& names) {
    Table table;
    std::string error;
    for (const std::string& name : names) EXPECT_TRUE(table.addColumn(name, Column(ColumnType::Real), &error)) << error;
    return table;
}

// The node as the oracle writes it: name[begin:end](arguments)
std::string written(const Expression& e, const ExpressionNode& n) {
    static const char* const kSigns[] = {"neg", "pos", "~", "+", "-", "*", "/", "//", "%", "**", "&", "|", "<", "<=", ">", ">=", "==", "!="};
    using Kind = ExpressionNode::Kind;
    std::string out;
    switch (n.kind) {
    case Kind::Integer: out = std::to_string(n.integer); break;
    case Kind::Real: {
        std::uint64_t bits;
        std::memcpy(&bits, &n.real, sizeof bits);
        char hex[17];
        std::snprintf(hex, sizeof hex, "%016" PRIx64, bits);
        out = hex;
        break;
    }
    case Kind::Boolean: out = n.boolean ? "true" : "false"; break;
    case Kind::Text: out = "text:" + n.text; break;
    case Kind::Column: out = "column:" + n.text; break;
    case Kind::Index: out = "index"; break;
    case Kind::Function: out = n.text; break;
    default: out = kSigns[int(n.kind) - int(Kind::Negate)]; break;
    }
    out += "[" + std::to_string(n.begin) + ":" + std::to_string(n.end) + "]";
    for (std::size_t i = 0; i < n.arguments.size(); ++i) out += (i == 0 ? "(" : ",") + written(e, e[n.arguments[i]]);
    return n.arguments.empty() ? out : out + ")";
}

// "message [begin:end]", or "" when the expression is taken
std::string refusal(const std::string& text, const Table& table) {
    ExpressionError error;
    if (parseExpression(text, table, &error)) return "";
    return error.message + " [" + std::to_string(error.begin) + ":" + std::to_string(error.end) + "]";
}

}  // namespace

TEST(ExpressionSyntax, TreesArePythons) {
    std::ifstream in(std::string(CALCULATE_PLOT_SOURCE_DIR) + "/tests/oracle/expression_syntax.json", std::ios::binary);
    std::ostringstream text;
    text << in.rdbuf();
    support::JsonError jsonError;
    const auto oracle = support::parseJson(text.str(), &jsonError);
    ASSERT_TRUE(oracle.has_value()) << jsonError.message;
    std::vector<std::string> names;
    for (const auto& n : oracle->find("columns")->items()) names.push_back(n.asString());
    const Table table = tableWith(names);
    int taken = 0;
    for (const auto& c : oracle->find("cases")->items()) {
        const std::string source = c.find("text")->asString();
        const auto& tree = *c.find("tree");
        ExpressionError error;
        const auto e = parseExpression(source, table, &error);
        EXPECT_EQ(e ? written(*e, e->back()) : "refused", tree.isString() ? tree.asString() : "refused") << source << "\n" << error.message;
        if (e) {
            ++taken;
        } else {
            EXPECT_FALSE(error.message.empty()) << source;
            EXPECT_LE(error.begin, error.end) << source;
            EXPECT_LE(error.end, source.size()) << source;
        }
    }
    EXPECT_GT(taken, 2500);
}

TEST(ExpressionSyntax, ErrorsSayWhatAndWhere) {
    const Table table = tableWith({"x", "flux", "my flux", "\u0394m", "index"});
    EXPECT_EQ(refusal("", table), "the expression is empty [0:0]");
    EXPECT_EQ(refusal("  ", table), "the expression is empty [2:2]");
    EXPECT_EQ(refusal("x +", table), "something is missing here [3:3]");
    EXPECT_EQ(refusal("x + * 2", table), "unexpected '*' [4:5]");
    EXPECT_EQ(refusal("x 2", table), "unexpected '2' [2:3]");
    EXPECT_EQ(refusal("x + $", table), "unexpected '$' [4:5]");
    EXPECT_EQ(refusal("x + \u00d7", table), "unexpected '\u00d7' [4:6]");
    EXPECT_EQ(refusal("(x + 1", table), "this '(' is not closed [0:1]");
    EXPECT_EQ(refusal("np.sqrt(x", table), "this '(' is not closed [7:8]");
    EXPECT_EQ(refusal("x == 'abc", table), "this text is not closed [5:9]");
    EXPECT_EQ(refusal("x + y", table), "there is no column 'y' [4:5]");
    EXPECT_EQ(refusal("x + Flux", table), "there is no column 'Flux'; there is 'flux' [4:8]");
    EXPECT_EQ(refusal("col('Flux')", table), "there is no column 'Flux'; there is 'flux' [4:10]");
    EXPECT_EQ(refusal("\u0394m + 1", table), "write this column as col(\"\u0394m\") [0:3]");
    EXPECT_EQ(refusal("sqrt(x)", table), "write np.sqrt [0:4]");
    EXPECT_EQ(refusal("pi * x", table), "write np.pi [0:2]");
    EXPECT_EQ(refusal("np.tanh(x)", table), "np.tanh is not supported [0:7]");
    EXPECT_EQ(refusal("np.sqrt + 1", table), "np.sqrt needs its argument in parentheses: np.sqrt(x) [0:7]");
    EXPECT_EQ(refusal("np.where(x, 1)", table), "np.where takes other arguments: np.where(condition, x, y) [0:14]");
    EXPECT_EQ(refusal("x = 1", table), "unexpected '='; to compare, write == [2:3]");
    EXPECT_EQ(refusal("x ^ 2", table), "unexpected '^'; for a power, write ** [2:3]");
    EXPECT_EQ(refusal("x > 1 & flux < 2", table), "put each comparison in parentheses: & and | are read before it [4:12]");
    EXPECT_EQ(refusal("x + 99999999999999999999", table), "this whole number needs more than 64 bits [4:24]");
    EXPECT_EQ(refusal("x + 007", table), "this is not a number as Python writes it [4:7]");
    EXPECT_EQ(refusal("x\n+ 1", table), "the expression must be on one line [1:2]");
}

// A column whose name means something else is reached with col()
TEST(ExpressionSyntax, NamesOfColumnsThatMeanSomethingElse) {
    const Table table = tableWith({"index", "np", "col", "not", "True"});
    ExpressionError error;
    for (const std::string name : {"index", "np", "col", "not", "True"}) {
        const auto e = parseExpression("col('" + name + "')", table, &error);
        ASSERT_TRUE(e) << name << ": " << error.message;
        EXPECT_EQ(e->back().kind, ExpressionNode::Kind::Column);
    }
    EXPECT_EQ(parseExpression("index", table, &error)->back().kind, ExpressionNode::Kind::Index);
    EXPECT_EQ(parseExpression("True", table, &error)->back().kind, ExpressionNode::Kind::Boolean);
}

TEST(ExpressionSyntax, SpacesBeforeCount) {
    ExpressionError error;
    const auto e = parseExpression(" \tx + 1", tableWith({"x"}), &error);
    ASSERT_TRUE(e) << error.message;
    EXPECT_EQ(written(*e, e->back()), "+[2:7](column:x[2:3],1[6:7])");
}

// Long sums are taken; what nests too deeply for the stack is refused
TEST(ExpressionSyntax, LengthAndDepth) {
    const Table table = tableWith({"x"});
    ExpressionError error;
    std::string sum = "x";
    for (int i = 0; i < 100000; ++i) sum += "+x";
    EXPECT_TRUE(parseExpression(sum, table, &error)) << error.message;
    const auto nested = [](int n, const std::string& open, const std::string& close) {
        std::string s;
        for (int i = 0; i < n; ++i) s += open;
        s += "x";
        for (int i = 0; i < n; ++i) s += close;
        return s;
    };
    EXPECT_TRUE(parseExpression(nested(90, "(", ")"), table, &error)) << error.message;
    for (const std::string open : {"(", "-", "not ", "x**", "np.sqrt("}) {
        EXPECT_FALSE(parseExpression(nested(100000, open, open.back() == '(' ? ")" : ""), table, &error)) << open;
        EXPECT_EQ(error.message, "the expression is nested too deeply") << open;
    }
}

TEST(ExpressionSyntax, NamesToComplete) {
    const Table table = tableWith({"flux", "my flux", "index", "say \"hi\\\"", "lambda", "\u0394m", "2nd"});
    std::vector<std::string> columns, others;
    ExpressionError error;
    for (const ExpressionName& n : expressionNames(table)) {
        if (n.kind == ExpressionName::Kind::Column) {
            EXPECT_TRUE(others.empty()) << "columns come first";
            const auto e = parseExpression(n.text, table, &error);
            ASSERT_TRUE(e) << n.text << ": " << error.message;
            columns.push_back(e->back().text);
            EXPECT_EQ(e->back().kind, ExpressionNode::Kind::Column);
        } else {
            others.push_back(n.text + (n.kind == ExpressionName::Kind::Function ? "(" + n.arguments + ")" : ""));
            if (n.kind == ExpressionName::Kind::Constant) {
                EXPECT_TRUE(parseExpression(n.text, table, &error)) << n.text << ": " << error.message;
            }
        }
    }
    EXPECT_EQ(columns, table.columnNames());
    ASSERT_FALSE(columns.empty());
    EXPECT_EQ(expressionNames(table)[0].text, "flux");
    EXPECT_EQ(expressionNames(table)[1].text, "col(\"my flux\")");
    EXPECT_EQ(expressionNames(table)[4].text, "col(\"lambda\")");
    for (const std::string wanted : {"index", "np.pi", "np.sqrt(x)", "np.where(condition, x, y)", "np.arctan2(y, x)"})
        EXPECT_EQ(std::count(others.begin(), others.end(), wanted), 1) << wanted;
}
