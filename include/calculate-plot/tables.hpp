#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace calculate_plot {

// Tables of data: named columns of equal length, each of one type, stored column by column.

enum class ColumnType {
    Integer,  // 64 bits, as NumPy's int64
    Real,     // as float64
    Boolean,
    Text,  // UTF-8
    Time,  // nanoseconds since 1970-01-01 UTC, as NumPy's datetime64[ns]
};

// A column. Any row may be missing: it has no value, which is not the same as holding NaN.
class Column {
public:
    explicit Column(ColumnType type) : type_(type) {}

    ColumnType type() const { return type_; }
    std::size_t size() const { return size_; }

    // Each adds a row, or returns false and adds nothing when the column is of another type.
    bool appendInteger(std::int64_t value);
    bool appendReal(double value);
    bool appendBoolean(bool value);
    bool appendText(std::string_view value);
    bool appendTime(std::int64_t nanoseconds);
    void appendMissing();

    bool missing(std::size_t row) const { return missingCount_ > 0 && !(valid_[row / 64] >> (row % 64) & 1); }
    std::size_t missingCount() const { return missingCount_; }

    // The value of a row, by the function of the column's type; `row` must be less than size(). A missing row
    // reads as 0, NaN, false or "".
    std::int64_t integer(std::size_t row) const { return integers_[row]; }
    double real(std::size_t row) const { return reals_[row]; }
    bool boolean(std::size_t row) const { return booleans_[row] != 0; }
    std::string_view text(std::size_t row) const;
    std::int64_t time(std::size_t row) const { return integers_[row]; }

    // The column with one value changed to that of a text, read as convertColumn reads it (a text is what is written, and an
    // empty one is missing). Nothing when it is not of the column's type, or there is no such row.
    friend std::optional<Column> withValue(const Column& column, std::size_t row, std::string_view text);

    // The rows where `mask` is true, or nothing when it has not one value for each row.
    std::optional<Column> slice(const std::vector<bool>& mask) const;
    Column head(std::size_t rows) const;  // the first rows

    std::string unit, description;

private:
    void addRow(bool valid);
    void appendFrom(const Column& other, std::size_t row);

    ColumnType type_;
    std::size_t size_ = 0, missingCount_ = 0;
    // The values, in the one that `type_` uses
    std::vector<std::int64_t> integers_;  // Integer and Time
    std::vector<double> reals_;
    std::vector<std::uint8_t> booleans_;
    std::string bytes_;              // the texts one after another,
    std::vector<std::size_t> ends_;  // and where each one ends
    std::vector<std::uint64_t> valid_;  // a bit for each row, 0 where missing; empty while no row is missing
};

std::optional<Column> withValue(const Column& column, std::size_t row, std::string_view text);

// The rows in the order of the column's values, the first the smallest, or the largest. Equal ones stay in the order they have;
// NaN comes after the numbers and what is missing at the end, in both.
std::vector<std::size_t> rowOrder(const Column& column, bool descending);

// Why an expression is refused, and the part of its text, in bytes, that is to blame (empty, at the end, when more was
// expected there).
struct ExpressionError {
    std::string message;
    std::size_t begin = 0, end = 0;
};

// Some of a table's rows, by a name that expressions can use as a condition: "bright & (flux < 100)".
struct Subset {
    std::string name;
    std::string expression;  // the condition that a row meets, or "" when the rows were given one by one:
    std::vector<bool> rows;
    int depth = 0;  // how many subsets it is made of, one within another
};

// Something said of a whole table, as a line of a file's header says it: the value is a text, and names may repeat.
struct Parameter {
    std::string name, value, unit, description;
    friend bool operator==(const Parameter& a, const Parameter& b) {
        return a.name == b.name && a.value == b.value && a.unit == b.unit && a.description == b.description;
    }
};

// (A copy costs little, whatever the number of rows: the columns are shared.)
class Table {
public:
    std::string name;
    std::vector<Parameter> parameters;

    std::size_t rows() const { return columns_.empty() ? 0 : columns_[0].column->size(); }
    std::vector<std::string> columnNames() const;

    // Adds a column after the last. False, with the reason in *error, when the name is empty or taken or the
    // column has not as many rows as the table's others.
    bool addColumn(const std::string& columnName, Column column, std::string* error);

    // Adds a column that an expression over the others makes. It is computed again when what it uses changes, so it always
    // holds what its expression says. False, with the reason in *error, when it cannot be.
    bool addDerivedColumn(const std::string& columnName, const std::string& expression, ExpressionError* error);
    // The expression that makes a column; "" for one that holds data, or for none.
    std::string columnExpression(std::string_view columnName) const;

    // Changes to a column. Each keeps the expressions of the derived columns and of the subsets true: they name a column by
    // its new name, and are computed again from its new values. False, with the reason in *error, when something would no
    // longer fit, and then nothing changes.
    bool setColumnExpression(std::string_view columnName, const std::string& expression, ExpressionError* error);  // of a derived one
    bool renameColumn(const std::string& columnName, const std::string& newName, std::string* error);
    bool replaceColumn(std::string_view columnName, Column column, std::string* error);  // the data, unit and description of one that is not derived
    bool removeColumn(const std::string& columnName, std::string* error);  // which no derived column and no subset uses
    bool moveColumn(std::string_view columnName, std::size_t place);       // to be the one of that number, from 0; past the end: the last
    // The derived columns, then the subsets, whose expressions name the column.
    std::vector<std::string> columnUsers(std::string_view columnName) const;

    // To a table with other data for `before`: its parameters, units and descriptions, where there are none here, its derived
    // columns, its subsets and its order of columns. False, with the reason in *error, when one does not fit, and then nothing changes.
    bool makeAsIn(const Table& before, std::string* error);

    // The column of that exact name, or nullptr. It stays valid until the table changes.
    const Column* column(std::string_view columnName) const;
    // Sets a column's unit and description; false when there is no such column.
    bool describeColumn(std::string_view columnName, const std::string& unit, const std::string& description);

    // Adds a subset: the rows that meet a condition over the columns and the subsets already there, or those where `rows` is
    // true. Its name is a plain Python one, not taken by a column. False, with the reason in *error, when it cannot be.
    bool addSubset(const std::string& subsetName, const std::string& expression, ExpressionError* error);
    bool addSubset(const std::string& subsetName, const std::vector<bool>& rows, ExpressionError* error);
    // Changes to a subset, which keep true the derived columns and the other subsets. Another condition, over the columns and the subsets that do not use this
    // one, or other rows; another name, which the expressions follow; or none of it, unless something uses it. False, with the reason in
    // *error, when it cannot be, and then nothing changes.
    bool setSubset(const std::string& subsetName, const std::string& expression, ExpressionError* error);
    bool setSubset(const std::string& subsetName, const std::vector<bool>& rows, ExpressionError* error);
    bool renameSubset(const std::string& subsetName, const std::string& newName, ExpressionError* error);
    bool removeSubset(const std::string& subsetName, std::string* error);
    // The derived columns, then the subsets, whose expressions name it.
    std::vector<std::string> subsetUsers(std::string_view subsetName) const;
    std::vector<std::string> subsetNames() const;
    // The subset of that exact name, or nullptr. It stays valid until one is added.
    const Subset* subset(std::string_view subsetName) const;

    // The rows where `mask` is true, without the subsets, or nothing when it has not one value for each row. Its columns all
    // hold data, those that were derived too.
    std::optional<Table> slice(const std::vector<bool>& mask) const;
    Table head(std::size_t rows) const;  // its first rows (as slice, without the derived columns' expressions and the subsets)

private:
    std::size_t indexOf(std::string_view columnName) const;  // (the number of columns when there is none)

    struct Named {
        std::string name;
        std::shared_ptr<const Column> column;  // shared by the copies of the table: it never changes
        std::string expression;                // of a derived one
    };
    friend class TableMaker;
    std::vector<Named> columns_;
    std::vector<Subset> subsets_;
    bool subsetNameIsFree(const std::string& subsetName, ExpressionError* error) const;
    bool rowsAreAsMany(const std::vector<bool>& subsetRows, ExpressionError* error) const;
    bool changeSubset(Subset changed, ExpressionError* error);  // for the one of its name
};

// A value as writeCsv writes it, without quotes: 0.1, True, 2026-01-02; "" where it is missing.
std::string valueText(const Column& column, std::size_t row);

// Values that a column of another type cannot hold.
struct Unconverted {
    std::size_t count = 0;
    std::vector<std::size_t> rows;  // the first of them, at most ten, from 0
    std::string example;            // the first one, as valueText writes it (its first 200 bytes)
    std::size_t rounded = 0;        // whole numbers that no double holds exactly: converted, to the nearest
};
// Whether there is a rule to turn one type into the other: always, but for times and numbers or conditions.
bool canConvert(ColumnType from, ColumnType to);
// The column with its values in another type; those that it cannot hold are missing, and are told in *left. A text is read as
// readText reads it (with the texts that stand for a missing value of a TextFormat as it is made); a real number is a whole one
// only when it has no fraction, and a number is a condition only when it is 0 or 1. Nothing when there is no rule.
std::optional<Column> convertColumn(const Column& column, ColumnType type, Unconverted* left);

// How a text file holds a table.
struct TextFormat {
    enum class Encoding { Utf8, Utf16LittleEndian, Utf16BigEndian, Windows1252 } encoding = Encoding::Utf8;
    char delimiter = ',';      // ' ': the columns are aligned with runs of spaces and tabs
    char quote = '"';          // '\0': none
    std::string comment;       // lines that begin with it are skipped; empty: none
    char decimalMark = '.';    // '.' or ','
    bool header = true;        // the names come first: in the first row,
    bool headerInComment = false;  // or in the comment line just above the data
    std::size_t skipLines = 0;     // at the start of the file, whatever they hold
    // Texts that stand for a missing value in a column of numbers, times or booleans. (In a column of text only an
    // empty field is missing: "NA" and "-" may be what it says.)
    std::vector<std::string> missing = {"NA", "N/A", "n/a", "null", "NULL", "None", "-", "?"};
};

// What a text file seems to hold, to show before reading it.
struct TextPreview {
    TextFormat format;
    bool headerAssumed = false;  // the first row is all text over columns of text: names, or data
    std::vector<std::string> names;  // of the columns: made unique, "column 3" where there is none
    std::vector<ColumnType> types;   // by the rows shown (reading decides them by every row)
    std::vector<std::vector<std::string>> rows;  // the first 200, without the names; a short row has fewer fields
};
// `skipLines`: lines at the start to leave out, as TextFormat's (they cannot be told from data).
TextPreview inspectText(std::string_view bytes, std::size_t skipLines = 0);
// The same, with a format chosen by the caller: the names, types and rows it gives.
TextPreview previewText(std::string_view bytes, const TextFormat& format);

// Something about a file that whoever reads it should know. `lines` are the first places, at most ten, by the line of
// the file (from 1) where the row begins; `count` is how many there are.
struct ImportNote {
    enum class Kind {
        MixedColumn,      // `column` is text because `count` of its values are not of `type`, which the others are
        RoundedIntegers,  // `column` is real because whole numbers in it need more than 64 bits: they lose digits
        ShortRows,        // rows with fewer fields than columns: the rest are missing
        LongRows,         // rows with more fields than names: "column N" holds them
        UnclosedQuote,    // the row's last field took the rest of the file
        Unread,           // `count` values of `column` are not of `type`, which the caller chose for it: they are missing
        LeftOut,          // `column` is not in the table: it holds what no column can (`example` is its type in the file)
    } kind = Kind::MixedColumn;
    std::string column;
    ColumnType type = ColumnType::Text;
    std::size_t count = 0;
    std::vector<std::size_t> lines;
    std::string example;  // MixedColumn, RoundedIntegers and Unread: the first of the values (its first 200 bytes)
};

// The table a text file holds. A column's type is decided by all its values: Integer, Real, Boolean or Time when every one that
// is not missing can be read as one, else Text (as it stands in the file, spaces included). Rows without fields are skipped.
Table readText(std::string_view bytes, const TextFormat& format, std::vector<ImportNote>* notes);

// What the caller of readText may choose besides the format.
struct ReadOptions {
    struct ColumnChoice {
        std::optional<ColumnType> type;  // nothing: by the values
        bool skip = false;               // leave the column out
    };
    std::vector<ColumnChoice> columns;  // in the file's order; those after the last are read by their values
    std::optional<bool> header;         // of a workbook's sheet: whether its first row has the names; nothing: when it is all texts
    // Called every few thousand rows with the part done, from 0 to 1; false stops the reading.
    std::function<bool(double done)> progress;
};
// The same, with these choices; nothing when `progress` stopped it.
std::optional<Table> readText(std::string_view bytes, const TextFormat& format, const ReadOptions& options, std::vector<ImportNote>* notes);

// A table of a file that may hold several: a workbook (.xlsx), whose sheets are its tables, a FITS file, a VOTable, or a
// Parquet, Feather or Arrow file, which hold one. (A column whose cells hold several values is a column for each: mags[0], mags[1]... The rest of its header is in the
// table's parameters.)
struct TableInFile {
    std::string name;
    bool hidden = false;  // the workbook does not show the sheet
    bool header = false;  // the first row was taken for the names
    Table sample;         // its first 200 rows, as they would be read by themselves
    bool more = false;    // it has others
};
// Whether these bytes are a file compressed with gzip (survey.fits.gz, data.csv.gz), by how they begin
bool isCompressed(std::string_view bytes);
// What it holds, checked against its checksum: of all its parts, when it is several one after another. Nothing, with the reason in
// *error, when it is damaged, cut short, or longer than 1 GiB (`most`).
std::optional<std::string> decompress(std::string_view bytes, std::string* error, std::size_t most = std::size_t(1) << 30);
// The same for one zlib stream (RFC 1950, what Python's zlib.compress gives), with nothing after it, and such a stream of `bytes`
std::optional<std::string> inflateZlib(std::string_view bytes, std::string* error, std::size_t most = std::size_t(1) << 30);
std::string deflateZlib(std::string_view bytes);

// Whether tablesIn and readTableIn are for these bytes, by how they begin (a project file is not one of theirs)
bool holdsTables(std::string_view bytes);
// What such a file holds, in its order, or nothing, with the reason in *error. (Of the options, only the header is used.)
std::optional<std::vector<TableInFile>> tablesIn(std::string_view bytes, const ReadOptions& options, std::string* error);
// One of them, by its place there. A cell's type is the file's own: a text that looks like a number stays a text. A cell with
// an error is missing; columns and rows without any value are left out. Notes tell the rows by their numbers in the
// sheet. Nothing with the reason in *error, or with "" there when `progress` stopped it.
std::optional<Table> readTableIn(std::string_view bytes, std::size_t which, const ReadOptions& options, std::vector<ImportNote>* notes, std::string* error);

// The table as a CSV file: the names, then a row on each line, with commas; a field that holds a comma, a quote or a line break
// is quoted (RFC 4180). Reals are written with the fewest digits that give them back, times as ISO 8601, conditions as True
// and False, and a missing value as an empty field. The subsets, units and descriptions are not written.
std::string writeCsv(const Table& table);

// A document of an application: tables with their subsets, and figures that may refer to them.
struct Project {
    std::vector<Table> tables;
    struct Figure {
        std::string name;
        std::string file;  // as calculate-plot.hpp's functions take it; kept byte by byte, and not checked
    };
    std::vector<Figure> figures;
    std::string application;  // what the application keeps beside them, in its own form
};
// The project as one file, a zip archive: document.json, which describes it, a file for each column (its values as they are
// in memory, little-endian), the figures. Nothing, with the reason in *error, when it is too large (1 GiB of data).
std::string writeProject(const Project& project, std::string* error);
// The project that such a file holds, or nothing, with the reason in *error: the file may come from anywhere, and is
// checked throughout. A file written again by another zip program is read too.
std::optional<Project> readProject(std::string_view bytes, std::string* error);

// The column an expression over `table` makes, or nothing, with the reason in *error. It is written as Python writes it with
// NumPy ("np.where(flux > 10, np.log10(flux), 0)", col("any name") for a column whose name is not a Python one, index for
// the number of the row from 0) and its values and types are NumPy's. What differs, by design:
//  - a row where a column that the expression uses is missing is missing in the result;
//  - "and", "or" and "not" work on each row, and so does a < b < c;
//  - a text written beside a time is read as one: t > "2026-02-01";
//  - refused: what no column can hold, arithmetic with times, and == between a text and a number.
std::optional<Column> evaluateExpression(std::string_view text, const Table& table, ExpressionError* error);

// The type of that column, without computing its values (which may still fail: whole numbers to a negative power)
std::optional<ColumnType> checkExpression(std::string_view text, const Table& table, ExpressionError* error);

// The rows that meet a condition over `table` (its columns and its subsets), or nothing, with the reason in *error. A row
// where the condition is missing, because a column it uses is, does not meet it, and does not meet "not" of it either.
std::optional<std::vector<bool>> subsetRows(const Table& table, std::string_view condition, ExpressionError* error);

// The conditions for the points (x, y) in a box, its edges included, and in a polygon (of at least three finite points, closed
// by itself; as matplotlib's Path.contains_points tells them). x and y are expressions.
std::string boxExpression(const std::string& x, double x0, double x1, const std::string& y, double y0, double y1);
std::string polygonExpression(const std::string& x, const std::string& y, const std::vector<std::pair<double, double>>& points);

// What the values of a column are like. Missing rows and those that hold NaN are counted and left out of the rest, which NumPy
// would compute so of what is left; what cannot be told (of no rows, of texts) is not there.
struct Statistics {
    std::size_t count = 0;       // the values
    std::size_t missing = 0;
    std::size_t notNumbers = 0;  // NaN
    std::size_t distinct = 0;    // different values, counted up to 10 000:
    bool moreDistinct = false;   // there are more
    // The first rows that hold the smallest and the largest value (a text's by its characters' numbers)
    std::optional<std::size_t> minimumRow, maximumRow;
    // Of numbers, and of conditions as 0 and 1
    std::optional<std::int64_t> integerSum;  // exact; not of reals, nor when it needs more than 64 bits
    std::optional<double> sum, mean;
    // Of numbers. The sample's deviation divides by count - 1 (np.std's ddof=1), the population's by count.
    std::optional<double> sampleDeviation, populationDeviation;
    std::optional<double> lowerQuartile, median, upperQuartile;  // np.percentile's, linear
    std::optional<double> skewness, excessKurtosis;  // m3 / m2 ** 1.5 and m4 / m2 ** 2 - 3 of the central moments
};
// Of all the rows, or of those where `subset` is true; nothing when it has not one value for each row.
std::optional<Statistics> columnStatistics(const Column& column, const std::vector<bool>* subset);

// A polynomial that numpy.polyfit fits to points, but for rounding (a reference {"$fit": ...} of a figure draws it).
struct PolynomialFit {
    std::vector<double> coefficients;  // of the highest power first
    std::size_t points = 0;            // that have both numbers
    double from = 0, to = 0;           // the least and the largest x
    double deviation = 0;              // the root of the mean square of what the points are off
    bool poorlyConditioned = false;    // NumPy warns of it: the places are too few or too close for this degree
};

// The rows of several tables one after another, in a new table without a name. Columns go together by their names, or by their
// places when `byPlace` (with the first table's names); a table without one has missing rows there. Whole numbers and real ones make
// a column of real ones, conditions and numbers one of numbers, and any other mixture one of texts. `origin`, when not empty, names
// a column more, with the name of the table of each row. *otherUnits are the columns whose units are not the same in all. Nothing,
// with the reason in *error, when there is no table or a name is taken.
std::optional<Table> concatenate(const std::vector<Table>& tables, bool byPlace, const std::string& origin, std::vector<std::string>* otherUnits, std::string* error);

// When a row of a table and one of another match
struct Matching {
    enum class By {
        Values,    // the columns hold the same values. (What is missing and NaN are equal to nothing.)
        Distance,  // the distance between the two points of 1 to 4 coordinates is not more than the tolerance
        Sky,       // the angle between the two directions, whose right ascension and declination are in degrees, is not more
    } by = By::Values;
    std::vector<std::string> first, second;  // the columns, as many of each table
    // In the coordinates' unit, or in seconds of arc: one for all, or one for each coordinate, and then the distance counts in tolerances
    std::vector<double> tolerance;
    // Columns with the error of each row, in the same unit, or "": a pair is then also not farther apart than the sum of its two errors
    std::string firstError, secondError;

    enum class Pairs { All, NearestOfFirst, NearestOfSecond, Mutual } pairs = Pairs::All;  // for each row of the first its nearest one, of the second, or both
    enum class Rows { Matched, AllOfFirst, AllOfSecond, AllOfBoth, OthersOfFirst, OthersOfSecond } rows = Rows::Matched;

    std::function<bool(double done)> progress;  // false stops it
};
// Which rows match, in the order of the first's, then of the second's
struct Match {
    struct Pair {
        std::size_t first, second;
        double distance;  // 0 between equal values
    };
    std::vector<Pair> pairs;
};
// Nothing, with the reason in *error, or with "" there when `progress` stopped it.
std::optional<Match> matchRows(const Table& first, const Table& second, const Matching& how, std::string* error);
// The table of the pairs, with the columns of both (with _1 and _2 where both have the name), and of those rows without one that are
// asked for; how far apart they are, "separation", when that was what counted; and, when a row is in several pairs, "group": a number
// for each set of rows that pairs join.
std::optional<Table> matched(const Table& first, const Table& second, const Matching& how, std::string* error);

// The rows of a table that match others of it (`second`, `secondError`, `pairs` and `rows` say nothing here), alone or through others: each group has a
// number, from 1. Which rows the table keeps: all, with "group" and "group_size", missing for those alone; without all but the first
// of each group; only those alone; only those in groups, with the two columns.
enum class Repeated { Mark, KeepFirst, OnlyAlone, OnlyGroups };
std::optional<Table> matchedWithin(const Table& table, const Matching& how, Repeated keep, std::string* error);

// What an expression over `table` may name, to complete what is being typed: the columns and the subsets, then the rest.
struct ExpressionName {
    enum class Kind { Column, Subset, Function, Constant } kind = Kind::Column;
    std::string text;       // as an expression writes it: flux, col("my flux"), np.sqrt, np.pi, index
    std::string arguments;  // of a function: "x", "condition, x, y"
};
std::vector<ExpressionName> expressionNames(const Table& table);

}  // namespace calculate_plot
