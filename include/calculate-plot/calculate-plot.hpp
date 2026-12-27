#pragma once

#include "calculate-plot/tables.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace calculate_plot {

// The library's version, "major.minor.patch".
std::string_view versionString();

// The third-party notices and licence texts that must travel with every copy of the library:
// NOTICE first, then the licence of every component compiled into it. Show them in an "About" or
// "Licences" view of any program that ships calculate-plot.
struct LicenceText {
    std::string_view path;  // where the text lives in the source tree, e.g. "LICENSES/FTL.txt"
    std::string_view text;
};
std::vector<LicenceText> licenceTexts();

// Drawing a figure file (the JSON call list `cplot export-py` turns into a matplotlib script). Each
// function returns nothing and says why in *error when the file cannot be read or drawn; what matplotlib
// 3.11.2 refuses is refused, and what calculate-plot does not do yet is refused as "not supported yet".
//
// The fonts are matplotlib's (fonts/ttf of the source tree): they are read from `fontDirectory`, or
// from the bytes useFontBytes gives for a file name.
//
// An argument may be a column of a table or an expression over its columns (tables.hpp), of all its rows or of those
// that meet a condition: {"$column": {"table": "stars", "column": "flux", "subset": "bright"}} and
// {"$expr": {"table": "stars", "expression": "np.log10(flux)"}}. A table whose rows are the cells of a grid gives a matrix,
// {"$grid": {"table": "cells", "x": "a", "y": "b", "z": "value"}}, NaN where no row is, and the positions of its columns or
// rows, with "axis": "x" or "axis": "y" in the place of "z". The tables are found by their names in `tables`.
// The polynomial that np.polyfit fits to points is a curve of 200 of them, whose x and y are {"$fit": {"x": the points' x,
// "y": their y, "degree": 1, "axis": "x"}} and the same with "axis": "y"; the points' are columns, expressions or numbers.
//
// Every function may be called from several threads at once, and gives the same answer whatever locale the
// application set (numbers are read and written with a decimal point, as Python does).

// Where the fonts' bytes come from, for an application that holds the font files itself (as
// resources): the bytes of a file by its name, or empty to look in the font directory. Set it once,
// before drawing; the bytes must stay valid. nullptr goes back to the directory alone.
void useFontBytes(std::function<std::string_view(std::string_view fileName)> bytes);

// Figure.savefig as a PNG (rcParams savefig.*): the file's bytes.
std::string drawPng(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// How large that PNG is, without drawing it, so that a program can refuse a figure that is too large for it: pixels across and
// up. (With bbox_inches='tight', the size before the figure is cut to what is drawn.) {0, 0}, with the reason in *error, when
// its calls cannot be run.
struct PixelSize {
    double width = 0, height = 0;
};
PixelSize savedSize(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// Figure.savefig as an SVG: the document.
std::string drawSvg(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// Figure.savefig as a PDF: the file's bytes.
std::string drawPdf(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// Figure.savefig as a PostScript file, or an encapsulated one (EPS): the file's bytes. Partly transparent colours are opaque in
// it, as PostScript has no transparency.
std::string drawPs(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);
std::string drawEps(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// The figure as a plain Python script that draws it with matplotlib.
std::string exportPython(std::string_view figureFile, std::string* error, const std::vector<Table>* tables = nullptr);

// The same for a figure file that refers to tables, with the columns, expressions and subsets as NumPy code instead of their
// values (which is what exportPython writes): "ax.scatter(ra[bright], np.log10(flux)[bright])". Only the columns it uses are
// read, from a CSV file for each table beside the script or from the script itself.
enum class TableData { Beside, Inline };
struct ScriptFile {
    std::string name;   // "stars.csv"
    std::string bytes;
};
struct Script {
    std::string text;
    std::vector<ScriptFile> files;  // to write in the script's directory, by these names
};
Script exportScript(std::string_view figureFile, const std::vector<Table>& tables, TableData data, std::string* error);
// The script, by that name, and its files as one zip archive, in which they are beside it; "", with the reason in *error, when
// they are too much for one.
std::string scriptArchive(const Script& script, const std::string& scriptName, std::string* error);

// The calls a figure file can make, as matplotlib defines them (data/schema.json, derived from
// matplotlib 3.11.2): for each call ("on": plt, figure, axes or axis), its parameters (name,
// positional, default) and the properties of the artist its other keywords set (name, aliases, valid
// values, kind: number, integer, bool, colour, choice with its choices, text or other). Each parameter
// and property has "supported": true when calculate-plot takes it, false when it refuses it as not
// supported yet, null when that could not be told (no sample value). JSON text; the fonts are needed
// for the calls that measure text.
std::string schema(const std::string& fontDirectory);

// An 8-bit RGBA image, rows from the top, 4 bytes per pixel, alpha not premultiplied.
struct Image {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> rgba;
};

// The figure on a screen with `devicePixelRatio` device pixels per logical pixel, as matplotlib's Qt
// canvas draws it: at the figure's dpi times the ratio, without the savefig settings.
Image drawScreen(std::string_view figureFile, double devicePixelRatio, const std::string& fontDirectory,
                 std::string* error, const std::vector<Table>* tables = nullptr);

// A widget the figure is shown in: its size in logical pixels and the screen's device pixels per logical pixel.
struct Canvas {
    double width = 0;
    double height = 0;
    double devicePixelRatio = 1;
};

// The figure in a widget, as matplotlib's Qt canvas draws it there: the figure's dpi times the ratio, the figure
// resized to the widget (Figure.set_size_inches(width * ratio / dpi, height * ratio / dpi)), then drawn without the
// savefig settings. A layout engine places the Axes again at that size; what tight_layout() or subplots_adjust()
// placed stays where it is in figure fractions. Sizes and ratios must be positive and finite.
Image drawCanvas(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// A gesture of matplotlib's navigation toolbar (NavigationToolbar2) on a canvas, from the press to the release, in
// logical pixels from the widget's top-left. Pan: the left button moves the view, the right one zooms it about the
// press point; Zoom: the rectangle from the press to the release, in with the left button, out with the right.
// Keys as matplotlib names them: "x" or "y" keep the gesture to one direction, "control" keeps the aspect (pan)
// and "shift" snaps a pan to an axis; others are no key.
// Free: a drag without a tool, which 3D axes answer: the left button turns the box as rcParams["axes3d.mouserotationstyle"]
// says ("control" snaps the angles to steps), the middle one moves the data and the right one zooms.
struct Gesture {
    enum class Tool { Pan, Zoom, Free, Pinch } tool = Tool::Pan;
    int button = 1;   // 1 left, 2 middle (does nothing with the toolbar's tools), 3 right
    std::string key;  // "", "x", "y", "control", "shift"
    double fromX = 0, fromY = 0, toX = 0, toY = 0;
    // The places between the two that the pointer was told of, in order: how the box of 3D axes turns depends on the way there
    // (all of it but the last place, from the press on). Nothing else reads them.
    std::vector<std::pair<double, double>> between = {};
    // Of Pinch, which matplotlib does not have: two fingers whose middle went from the first point to the second, and whose distance
    // is now so many times what it was. What was under them stays there, and is that much larger.
    double factor = 1;
};

// The figure file after the gesture: the view each moved Axes is left with, as set_xlim / set_ylim calls (of 3D
// axes also set_zlim, and view_init when it turned) at the end
// of its calls (by the names the file gives the Axes). The same file when the toolbar would do nothing (a press
// outside every Axes, a zoom of less than 5 pixels, the middle button).
std::string navigate(std::string_view figureFile, const Canvas& canvas, const Gesture& gesture, const std::string& fontDirectory,
                     std::string* error, const std::vector<Table>* tables = nullptr);

// What matplotlib's toolbar shows for the pointer at each point (logical pixels from the canvas' top-left): the
// coordinates under it as the Axes' format_coord writes them ("(x, y) = (1.25, 3.0)", the twins of an Axes
// joined by " | "; of 3D axes, the place on the nearest plane behind the data), "" outside every Axes. Each call draws the figure once, so ask for several points at a time.
std::vector<std::string> pointerTexts(std::string_view figureFile, const Canvas& canvas, const std::vector<std::pair<double, double>>& points,
                                      const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);

// What is under a point of the drawn figure (logical pixels from the canvas' top-left): the topmost layer there, by the number
// of its call among the file's calls (those of figureCalls), and, when its data are a table's, the table and the row, from 0, of
// the point, marker, bar or cell that is nearest. No row where a layer draws no one thing for each (a histogram's bars, a
// contour), nor for a layer within a block of calls.
struct Picked {
    std::size_t call = 0;
    std::string table;
    std::optional<std::size_t> row;
};
// Nothing, and no error, where there is no layer.
std::optional<Picked> pick(std::string_view figureFile, const Canvas& canvas, double x, double y, const std::string& fontDirectory,
                           std::string* error, const std::vector<Table>* tables = nullptr);

// Where the rows of the tables are on the drawn figure: for each layer that draws a point, marker, bar or cell for each row (of
// plot with several lines, one for each), its rows and the place of each one in logical pixels from the canvas' top-left: a
// marker's or a cell's middle, a bar's end. NaN when it is outside the view, or has no value.
struct LayerRows {
    std::size_t call = 0;
    std::string axes;  // its name in the file
    std::string table;
    std::vector<std::size_t> rows;
    std::vector<double> x, y;
};
std::vector<LayerRows> layerRows(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory, std::string* error,
                                 const std::vector<Table>& tables);

// Points of the canvas (logical pixels from its top-left) in the data coordinates of the Axes that a call draws in, by the exact
// inverse of its scales; of a polar one, the angle and the radius. Nothing when the call draws in none.
struct DataPoints {
    bool polar = false;
    std::vector<std::pair<double, double>> at;
};
std::optional<DataPoints> dataPoints(std::string_view figureFile, const Canvas& canvas, std::size_t call,
                                     const std::vector<std::pair<double, double>>& points, const std::string& fontDirectory, std::string* error,
                                     const std::vector<Table>* tables = nullptr);

// Which of the points are inside the region with those corners, which need not close it, by the rule of matplotlib's
// Path.contains_points. A point that is not finite is in none.
std::vector<bool> inRegion(const std::vector<std::pair<double, double>>& corners, const std::vector<double>& x, const std::vector<double>& y);

// The rows of each layer inside a region of the canvas: `layers` as layerRows gives them, with those points only.
std::vector<LayerRows> regionRows(const std::vector<LayerRows>& layers, const std::vector<std::pair<double, double>>& corners);

// A figure drawn in a canvas once and kept, to be asked what the functions above answer without drawing it again: what a
// widget wants while the pointer moves. Each question gives what the function of the same name gives for the same figure
// file, canvas and tables; none changes the figure. For one thread at a time.
class DrawnFigure {
public:
    // nullptr and why, where drawCanvas would fail
    static std::unique_ptr<DrawnFigure> open(std::string_view figureFile, const Canvas& canvas, const std::string& fontDirectory,
                                             std::string* error, const std::vector<Table>* tables = nullptr);
    ~DrawnFigure();
    DrawnFigure(const DrawnFigure&) = delete;
    DrawnFigure& operator=(const DrawnFigure&) = delete;

    Image image(std::string* error);
    std::string navigate(const Gesture& gesture, std::string* error) const;
    std::vector<std::string> pointerTexts(const std::vector<std::pair<double, double>>& points, std::string* error) const;
    std::optional<Picked> pick(double x, double y, std::string* error) const;
    std::vector<LayerRows> layerRows(std::string* error) const;
    std::optional<DataPoints> dataPoints(std::size_t call, const std::vector<std::pair<double, double>>& points, std::string* error) const;

private:
    struct Kept;
    explicit DrawnFigure(std::unique_ptr<Kept> kept);
    std::unique_ptr<Kept> kept_;
};

// Editing a figure file. Values are JSON text as figure files write them; whatever is not edited keeps its exact
// text. Each edit returns the new file, or "" and why when the result would not be a figure file (a call that is
// not one, an object used before a call names it).

// One call of a figure file: the object it is made on ("" for pyplot), its method, its arguments and keywords
// (JSON text, in order) and the names its result gets.
struct FigureCall {
    std::string on, method;
    std::vector<std::string> arguments;
    std::vector<std::pair<std::string, std::string>> keywords;
    std::vector<std::string> as;
    bool hidden = false;  // ("hidden": true) kept in the file, but not made, nor what uses an object it would make
    bool solid = false;   // it is on 3D axes, which take other data for some calls (the "3d" ones of the schema)
};
std::vector<FigureCall> figureCalls(std::string_view figureFile, std::string* error);
// Call `call`'s keyword `name` set to `value` (in the place of an alias of the same property, else last), or removed
// with its aliases when `value` is empty.
std::string setKeyword(std::string_view figureFile, std::size_t call, const std::string& name, const std::string& value,
                       const std::vector<std::string>& aliases, std::string* error);
// Call `call`'s positional argument `position` set to `value` (one past the last appends it).
std::string setArgument(std::string_view figureFile, std::size_t call, std::size_t position, const std::string& value, std::string* error);
std::string setArguments(std::string_view figureFile, std::size_t call, const std::vector<std::string>& values, std::string* error);  // all of them
// A call (JSON text of the call's object) added after the last; a call removed.
std::string appendCall(std::string_view figureFile, const std::string& call, std::string* error);
std::string removeCall(std::string_view figureFile, std::size_t call, std::string* error);
// A call as a layer of the plot. Hidden, or made again (then its member goes); removed with the calls that use what it
// made; made after or before another, `past`, with those that use what it made; and made twice, the copy after it and
// without its names.
std::string setHidden(std::string_view figureFile, std::size_t call, bool hidden, std::string* error);
std::string removeLayer(std::string_view figureFile, std::size_t call, std::string* error);
std::string moveCall(std::string_view figureFile, std::size_t call, std::size_t past, std::string* error);
std::string duplicateCall(std::string_view figureFile, std::size_t call, std::string* error);
// The figure whose subplots call makes so many rows and columns of panels. Each panel keeps its place and its calls, which say
// its new name; one that goes must have none.
std::string setPanels(std::string_view figureFile, int rows, int columns, std::string* error);
// The name of what the call makes, for others to refer to.
std::string setName(std::string_view figureFile, std::size_t call, const std::string& name, std::string* error);
// The names of the tables its calls refer to, each once, in the order they come.
std::vector<std::string> figureTables(std::string_view figureFile, std::string* error);
// The figure with that table's references under another name; without the calls that refer to it, and without those that
// use an object those calls made.
std::string renameTable(std::string_view figureFile, const std::string& table, const std::string& name, std::string* error);
std::string removeTable(std::string_view figureFile, const std::string& table, std::string* error);
// The values that a reference stands for, {"$column": ...}, {"$expr": ...}, {"$grid": ...} or {"$fit": ...}, as a figure file would
// write them.
std::string tableValues(std::string_view reference, const std::vector<Table>& tables, std::string* error);
// The fit that a {"$fit": ...} stands for
std::optional<PolynomialFit> fitOf(std::string_view reference, const std::vector<Table>& tables, std::string* error);
// The figure with those values in the place of every reference: the same figure, which needs no tables. One without references
// comes back as it is.
std::string withTableValues(std::string_view figureFile, const std::vector<Table>& tables, std::string* error);
// The same for the columns of `table`, as it is before the change: those that its calls name, in expressions and conditions
// too; under another name; without the calls that name one.
std::vector<std::string> figureColumns(std::string_view figureFile, const Table& table, std::string* error);
std::string renameColumn(std::string_view figureFile, const Table& table, const std::string& column, const std::string& name, std::string* error);
std::string removeColumn(std::string_view figureFile, const Table& table, const std::string& column, std::string* error);
// And for its subsets: those that the calls' conditions name.
std::vector<std::string> figureSubsets(std::string_view figureFile, const Table& table, std::string* error);
std::string renameSubset(std::string_view figureFile, const Table& table, const std::string& subset, const std::string& name, std::string* error);
std::string removeSubset(std::string_view figureFile, const Table& table, const std::string& subset, std::string* error);
// The figure's Axes (Figure.axes, in order) by the names the file gives them ("" for an Axes it does not name).
std::vector<std::string> axesNames(std::string_view figureFile, const std::string& fontDirectory, std::string* error, const std::vector<Table>* tables = nullptr);
// matplotlib's bundled style sheets by name (without "default", the defaults themselves).
std::vector<std::string> styleNames();
// matplotlib's settings (rcParams) that change what is drawn, in alphabetical order, each with its default as JSON text; those
// that a figure sets itself, over its style; and the figure with one set to a value, or without it (empty).
std::vector<std::pair<std::string, std::string>> rcDefaults();
std::vector<std::pair<std::string, std::string>> figureRc(std::string_view figureFile, std::string* error);
std::string setRc(std::string_view figureFile, const std::string& key, const std::string& value, std::string* error);
// The names of the colour maps, and so many colours of one from its first to its last, 0xAARRGGBB; none if there is no such map.
std::vector<std::string> colormapNames();
std::vector<std::uint32_t> colormapColours(const std::string& name, int count);
// The figure file's style (plt.style.use's argument: a name or a list of names as JSON text), or none when empty.
std::string setStyle(std::string_view figureFile, const std::string& style, std::string* error);
// The figure's calls run without drawing: what they refuse, or "" (what only a drawing finds is not seen).
std::string checkFigure(std::string_view figureFile, const std::string& fontDirectory, const std::vector<Table>* tables = nullptr);

}  // namespace calculate_plot
