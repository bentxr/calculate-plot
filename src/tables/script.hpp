#pragma once
// Columns of tables and expressions over them as the lines of a Python script that works with NumPy.

#include "calculate-plot/calculate-plot.hpp"
#include "tables/expression.hpp"

#include <map>
#include <set>
#include <string>
#include <vector>

namespace calculate_plot::tables {

class TableCode {
public:
    // `taken`: names that the rest of the script uses
    TableCode(TableData data, std::set<std::string> taken);

    // The Python expression for the values, over what lines() define, of all the rows or of those that meet `subset` (when it
    // is not empty). They are drawn as model::resolveTables' are; what it refuses must not be asked for.
    std::string column(const Table& table, const std::string& name, const std::string& subset);
    std::string expression(const Table& table, const std::string& text, const std::string& subset);
    // The matrix of `z` over the grid of the columns x and y, or the positions along its `axis` ("x" or "y")
    std::string grid(const Table& table, const std::string& x, const std::string& y, const std::string& axis, const std::string& z, const std::string& subset);

    // The places or the values of the polynomial that is fitted to the values of these expressions
    std::string fit(const std::string& x, const std::string& y, int degree, bool places);

    // What the script needs before its calls: the modules csv and pathlib, matplotlib's Path, the lines that make the columns
    bool readsFiles() const { return !files.empty(); }
    // "from matplotlib.path import Path", or ""
    std::string pathImport() const { return !usesPath_ ? "" : "from matplotlib.path import Path" + (path_ == "Path" ? "" : " as " + path_) + "\n"; }
    std::string lines() const;
    std::vector<ScriptFile> files;

private:
    // The names a table's parts have in the script, each made at its first use
    struct Used {
        std::string prefix;     // of names that are taken without it
        std::string variable;   // the dictionary of the file's columns
        std::string index;
        std::map<std::string, std::string> columns, missing, subsets;
        struct Grid {
            std::string rows, x, y;  // which rows are on it, and its positions
            std::map<std::string, std::string> matrices;
        };
        std::map<std::vector<std::string>, Grid> grids;  // by x, y and subset
    };
    struct Parsed;  // an expression and what its parts are

    TableData data_;
    std::set<std::string> taken_, fileNames_;
    std::map<const Table*, Used> used_;
    std::string path_, reader_, lines_;  // (the names of matplotlib's Path and of the function that reads a file)
    bool usesPath_ = false, longFields_ = false;
    std::string fitter_;  // the name of the function that fits, when there is a fit
    std::map<std::string, std::pair<std::string, std::string>> fits_;  // the names of its places and values, by its call

    std::string freeName(const std::string& name, const std::string& prefix, bool plainNames = true);
    Used& used(const Table& table);
    std::string dictionary(const Table& table);
    std::string rowCount(const Table& table);
    std::string columnVariable(const Table& table, const std::string& name);
    std::string missingVariable(const Table& table, const std::string& name);
    std::string indexVariable(const Table& table);
    std::string subsetVariable(const Table& table, const std::string& name);
    std::string rowsAt(const Table& table, const std::vector<std::size_t>& rows);

    static Parsed parsed(const Table& table, const std::string& text);
    std::string code(const Parsed& e, int part);
    std::string operand(const Parsed& e, int part);
    std::string asTime(const Parsed& e, int part);
    std::string perRow(const Parsed& e, int part);
    static bool mayMiss(const Parsed& e, int part);
    std::vector<std::string> missingTerms(const Parsed& e, int part);
    std::string missingRows(const Parsed& e, int part);
    static bool settles(const Parsed& e, int part);
    struct Code {
        std::string text;
        bool atom = false;  // needs no parentheses to be indexed
    };
    Code finished(const Parsed& e, const std::string& subset);
};

}  // namespace calculate_plot::tables
