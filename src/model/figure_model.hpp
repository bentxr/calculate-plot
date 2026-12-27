#pragma once

#include "calculate-plot/tables.hpp"
#include "support/json.hpp"
#include "tables/script.hpp"

#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace calculate_plot::model {

// A figure as the ordered list of matplotlib calls that draws it (the figure file, JSON):
//   {"version": 1, "style": "ggplot" | [names...], "rc": {...rcParams...},
//    "calls": [{"on": "ax", "call": "plot", "args": [...], "kwargs": {...}, "as": "line"}, ...]}
// A call without "on" is a pyplot function (plt.figure, plt.subplots). "as" names the result (a list
// of names unpacks it); "on" may go on to attributes of the object ("ax.xaxis"). Values are JSON
// values; {"$tuple": [...]} is a Python tuple, {"$float": "nan" | "inf" | "-inf"} a float JSON cannot
// write, {"$new": "NullFormatter"} a new object of a class pyplot holds, made without arguments, and
// {"$ref": "tri"} the object an earlier call named (exported as the bare name). {"$cycler": {"color": ["r", "g"]}}
// is a property cycle (exported as cycler(color=['r', 'g'])). A call may be on "plt.rcParams" ("update") or "plt.style"
// ("use"), and those that return a context (plt.rc_context, plt.style.context, and plt.xkcd if wanted) have the calls made in it as "calls": a
// with block.
struct Call {
    std::string on;      // the object called ("fig", "ax", "axs[1]"), or empty for pyplot
    std::string method;
    std::vector<support::Json> args;
    std::vector<std::pair<std::string, support::Json>> kwargs;
    std::vector<std::string> as;
    std::vector<Call> calls;  // the calls of a with block
    bool hidden = false;      // kept in the file, not made: parseFigure leaves it out, with what uses what it makes
    bool with = false;        // it has them (plt.xkcd is a call or a block)
    std::size_t number = 0;   // its place among the calls of the file, the hidden ones counted (of a block: among its own)
    bool isBlock() const { return method == "rc_context" || (on == "plt.style" && method == "context") || (with && on.empty() && method == "xkcd"); }
};

struct Figure {
    support::Json style;  // plt.style.use's argument, before the rcParams: a name or a list of names; null: none
    std::vector<std::pair<std::string, support::Json>> rc;
    std::vector<Call> calls;
};

// The names of the objects that a value refers to ({"$ref": name}), added to `names`; and the name of the object a call is
// on: "ax" of "ax", "axs" of "axs[0, 1]", "ax" of "ax.yaxis"
void namesIn(const support::Json& value, std::vector<std::string>* names);
std::string rootName(const std::string& on);

std::optional<Figure> parseFigure(std::string_view json, std::string* error);

// The columns and expressions of tables that the figure's calls refer to, replaced by their values: {"$column": {"table":
// name, "column": name}} and {"$expr": {"table": name, "expression": text}}, each perhaps with "subset": a condition (the
// name of one, or an expression). A table whose rows are the cells of a grid gives a matrix, {"$grid": {"table": name, "x": name,
// "y": name, "z": name}}, NaN where no row is, and the positions of its columns or rows, with "axis": "x" or "y" in the place of z, or, with
// "mesh": "x" or "y", those of each cell, as np.meshgrid gives them. The points of a fitted
// polynomial are {"$fit": {"x": values, "y": values, "degree": n, "axis": "x" or "y"}}. False and why when one is not there or cannot be computed.
bool resolveTables(Figure* figure, const std::vector<Table>* tables, std::string* error);
// The modules of matplotlib that calls may be on: "mpatches", "offsetbox" ...
const std::set<std::string>& callModules();
// The same for one value, which must be one that a figure file may hold (isValue).
bool isValue(const support::Json& value, std::string* error);
bool resolveTables(support::Json* value, const std::vector<Table>& tables, std::string* error);
// The same for the calls of a figure file, each as its JSON, those in blocks and the hidden ones too; *any: there was a reference.
bool resolveTables(std::vector<support::Json>* calls, const std::vector<Table>& tables, bool* any, std::string* error);

// The table that a call's data refer to first, and how many points, markers, bars or cells it draws of it, one for each row of the
// reference's subset or each cell of its grid; and, of each row that has one, which. Nothing for a call that draws no one
// thing for each value it is given, or refers to no table.
struct CallRows {
    std::string table;
    std::size_t count = 0;
    std::vector<std::pair<std::size_t, std::size_t>> items;  // row and item, in the order of the rows
};
std::optional<CallRows> rowsOf(const Call& call, const std::vector<Table>& tables);

// The row that item `index` of the `count` that a call draws is: of the table that its data refer to first, which must have
// that many rows in the reference's subset, or that many cells in the grid. The table's name alone when there is no such row.
struct TableRow {
    std::string table;
    std::optional<std::size_t> row;
};
std::optional<TableRow> rowOf(const Call& call, const std::vector<Table>& tables, std::optional<std::size_t> index, std::size_t count);

// The members of a reference that are names of columns
bool namesAColumn(const std::string& member);
bool isTableReference(const support::Json& value);
bool isFit(const support::Json& v);
std::string pythonOf(const support::Json& value);  // as an exported script writes it
std::optional<PolynomialFit> fitOf(const support::Json& fit, const std::vector<Table>& tables, std::string* error);

// A plain Python script that draws the same figure with matplotlib.
std::string exportPython(const Figure& figure, std::string_view version, const tables::TableCode* tables = nullptr);

// The same references replaced by Python code over the tables' columns, for exportPython; what it returns makes the columns.
// Only for a figure that resolveTables takes.
tables::TableCode codeOfTables(Figure* figure, const std::vector<Table>& tables, TableData data);

// The functions a figure file may name with {"$func": name} (written as that name in the script)
const std::set<std::string>& namedFunctions();

}  // namespace calculate_plot::model
