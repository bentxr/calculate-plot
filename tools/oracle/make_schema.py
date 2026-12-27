#!/usr/bin/env python3
"""Write data/schema.json: the calls calculate-plot draws, as matplotlib 3.11.2 defines them, for an
editor to offer: each call's parameters (from its signature: name, positional, default; the type its
docstring gives, and a kind) and the properties of
the artist its other keywords go to (from matplotlib's ArtistInspector: the setters, their aliases and
the valid values matplotlib documents, with a kind an editor can use: number, integer, bool, colour,
choice, text or other).

  tools/oracle/.venv/bin/python -I tools/oracle/make_schema.py
"""
import inspect
import json
import pathlib
import re
import warnings

import matplotlib

matplotlib.use("agg")
import matplotlib.pyplot as plt  # noqa: E402
from matplotlib import artist, axis, collections, contour, image, legend, lines, offsetbox, patches, patheffects, quiver, table, text  # noqa: E402
from matplotlib.axes import Axes  # noqa: E402
from matplotlib.figure import Figure  # noqa: E402
from matplotlib.projections.polar import PolarAxes  # noqa: E402
from mpl_toolkits.axes_grid1 import anchored_artists, axes_divider, inset_locator  # noqa: E402
from mpl_toolkits.mplot3d import Axes3D  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parents[2]
assert matplotlib.__version__ == "3.11.2"
warnings.simplefilter("ignore")

# (where it is called, the call, the function, the artist class its other keywords set)
CALLS = [
    ("plt", "figure", plt.figure, None),
    ("plt", "subplots", plt.subplots, None),
    ("figure", "add_subplot", Figure.add_subplot, None),
    ("figure", "add_axes", Figure.add_axes, None),
    ("figure", "suptitle", Figure.suptitle, text.Text),
    ("figure", "text", Figure.text, text.Text),
    ("figure", "subplots_adjust", Figure.subplots_adjust, None),
    ("figure", "tight_layout", Figure.tight_layout, None),
    ("axes", "plot", Axes.plot, lines.Line2D),
    ("axes", "scatter", Axes.scatter, collections.PathCollection),
    ("axes", "fill_between", Axes.fill_between, collections.FillBetweenPolyCollection),
    ("axes", "fill_betweenx", Axes.fill_betweenx, collections.FillBetweenPolyCollection),
    ("axes", "errorbar", Axes.errorbar, lines.Line2D),
    ("axes", "axhline", Axes.axhline, lines.Line2D),
    ("axes", "axvline", Axes.axvline, lines.Line2D),
    ("axes", "axhspan", Axes.axhspan, patches.Rectangle),
    ("axes", "axvspan", Axes.axvspan, patches.Rectangle),
    ("axes", "bar", Axes.bar, patches.Rectangle),
    ("axes", "barh", Axes.barh, patches.Rectangle),
    ("axes", "hist", Axes.hist, patches.Rectangle),
    ("axes", "fill", Axes.fill, patches.Polygon),
    ("axes", "annotate", Axes.annotate, text.Annotation),
    ("axes", "bar_label", Axes.bar_label, text.Annotation),
    ("axes", "step", Axes.step, lines.Line2D),
    ("axes", "stairs", Axes.stairs, patches.StepPatch),
    ("axes", "stem", Axes.stem, None),
    ("axes", "boxplot", Axes.boxplot, None),
    ("axes", "violinplot", Axes.violinplot, None),
    ("axes", "pie", Axes.pie, None),
    ("axes", "hlines", Axes.hlines, collections.LineCollection),
    ("axes", "vlines", Axes.vlines, collections.LineCollection),
    ("axes", "text", Axes.text, text.Text),
    ("axes", "set_title", Axes.set_title, text.Text),
    ("axes", "set_xlabel", Axes.set_xlabel, text.Text),
    ("axes", "set_ylabel", Axes.set_ylabel, text.Text),
    ("axes", "set_xlim", Axes.set_xlim, None),
    ("axes", "set_ylim", Axes.set_ylim, None),
    ("axes", "set_xscale", Axes.set_xscale, None),
    ("axes", "set_yscale", Axes.set_yscale, None),
    ("axes", "grid", Axes.grid, lines.Line2D),
    ("axes", "legend", legend.Legend.__init__, None),
    ("axes", "loglog", Axes.loglog, lines.Line2D),
    ("axes", "semilogx", Axes.semilogx, lines.Line2D),
    ("axes", "semilogy", Axes.semilogy, lines.Line2D),
    ("axes", "ecdf", Axes.ecdf, lines.Line2D),
    ("axes", "eventplot", Axes.eventplot, collections.LineCollection),
    ("axes", "stackplot", Axes.stackplot, collections.FillBetweenPolyCollection),
    ("axes", "grouped_bar", Axes.grouped_bar, patches.Rectangle),
    ("axes", "broken_barh", Axes.broken_barh, collections.PolyCollection),
    ("axes", "axline", Axes.axline, lines.Line2D),
    ("axes", "arrow", Axes.arrow, patches.FancyArrow),
    ("axes", "hist2d", Axes.hist2d, collections.QuadMesh),
    ("axes", "hexbin", Axes.hexbin, collections.PolyCollection),
    ("axes", "imshow", Axes.imshow, image.AxesImage),
    ("axes", "matshow", Axes.matshow, image.AxesImage),
    ("axes", "spy", Axes.spy, None),
    ("axes", "pcolor", Axes.pcolor, collections.PolyQuadMesh),
    ("axes", "pcolormesh", Axes.pcolormesh, collections.QuadMesh),
    ("axes", "contour", Axes.contour, None),
    ("axes", "contourf", Axes.contourf, None),
    ("axes", "triplot", Axes.triplot, lines.Line2D),
    ("axes", "tripcolor", Axes.tripcolor, collections.PolyCollection),
    ("axes", "tricontour", Axes.tricontour, None),
    ("axes", "tricontourf", Axes.tricontourf, None),
    ("axes", "quiver", Axes.quiver, collections.PolyCollection),
    ("axes", "barbs", Axes.barbs, collections.PolyCollection),
    ("axes", "streamplot", Axes.streamplot, None),
    ("axes", "acorr", Axes.acorr, lines.Line2D),
    ("axes", "xcorr", Axes.xcorr, lines.Line2D),
    ("axes", "psd", Axes.psd, lines.Line2D),
    ("axes", "csd", Axes.csd, lines.Line2D),
    ("axes", "cohere", Axes.cohere, lines.Line2D),
    ("axes", "magnitude_spectrum", Axes.magnitude_spectrum, lines.Line2D),
    ("axes", "angle_spectrum", Axes.angle_spectrum, lines.Line2D),
    ("axes", "phase_spectrum", Axes.phase_spectrum, lines.Line2D),
    ("axes", "specgram", Axes.specgram, image.AxesImage),
    ("axes", "tick_params", Axes.tick_params, None),
    ("axes", "twinx", Axes.twinx, None),
    ("axes", "twiny", Axes.twiny, None),
    ("axes", "inset_axes", Axes.inset_axes, None),
    ("axes", "indicate_inset", Axes.indicate_inset, patches.Rectangle),
    ("axes", "indicate_inset_zoom", Axes.indicate_inset_zoom, patches.Rectangle),
    ("axes", "secondary_xaxis", Axes.secondary_xaxis, None),
    ("axes", "secondary_yaxis", Axes.secondary_yaxis, None),
    # what is made from a layer, and beside it
    ("figure", "colorbar", Figure.colorbar, None),
    ("figure", "supxlabel", Figure.supxlabel, text.Text),
    ("figure", "supylabel", Figure.supylabel, text.Text),
    ("axes", "clabel", Axes.clabel, None),
    ("axes", "quiverkey", Axes.quiverkey, None),
    ("axes", "table", table.table, None),
    # the axes themselves
    ("axes", "axis", Axes.axis, None),
    ("axes", "set_aspect", Axes.set_aspect, None),
    ("axes", "set_box_aspect", Axes.set_box_aspect, None),
    ("axes", "set_facecolor", Axes.set_facecolor, None),
    ("axes", "set_axis_off", Axes.set_axis_off, None),
    ("axes", "set_axisbelow", Axes.set_axisbelow, None),
    ("axes", "invert_xaxis", Axes.invert_xaxis, None),
    ("axes", "invert_yaxis", Axes.invert_yaxis, None),
    ("axes", "margins", Axes.margins, None),
    ("axes", "set_xticks", Axes.set_xticks, text.Text),
    ("axes", "set_yticks", Axes.set_yticks, text.Text),
    ("axes", "minorticks_on", Axes.minorticks_on, None),
    ("axes", "minorticks_off", Axes.minorticks_off, None),
    ("axes", "locator_params", Axes.locator_params, None),
    ("axes", "ticklabel_format", Axes.ticklabel_format, None),
    ("axes", "label_outer", Axes.label_outer, None),
    # of polar axes
    ("polar", "set_theta_zero_location", PolarAxes.set_theta_zero_location, None),
    ("polar", "set_theta_direction", PolarAxes.set_theta_direction, None),
    ("polar", "set_theta_offset", PolarAxes.set_theta_offset, None),
    ("polar", "set_thetamin", PolarAxes.set_thetamin, None),
    ("polar", "set_thetamax", PolarAxes.set_thetamax, None),
    ("polar", "set_thetagrids", PolarAxes.set_thetagrids, text.Text),
    ("polar", "set_rgrids", PolarAxes.set_rgrids, text.Text),
    ("polar", "set_rmin", PolarAxes.set_rmin, None),
    ("polar", "set_rmax", PolarAxes.set_rmax, None),
    ("polar", "set_rorigin", PolarAxes.set_rorigin, None),
    ("polar", "set_rlabel_position", PolarAxes.set_rlabel_position, None),
    # of 3D axes: those they have of their own, and those that take other data there
    ("3d", "plot", Axes3D.plot, lines.Line2D),
    ("3d", "scatter", Axes3D.scatter, collections.PathCollection),
    ("3d", "stem", Axes3D.stem, None),
    ("3d", "errorbar", Axes3D.errorbar, lines.Line2D),
    ("3d", "bar", Axes3D.bar, patches.Rectangle),
    ("3d", "bar3d", Axes3D.bar3d, collections.PolyCollection),
    ("3d", "fill_between", Axes3D.fill_between, collections.PolyCollection),
    ("3d", "plot_surface", Axes3D.plot_surface, collections.PolyCollection),
    ("3d", "plot_wireframe", Axes3D.plot_wireframe, collections.LineCollection),
    ("3d", "plot_trisurf", Axes3D.plot_trisurf, collections.PolyCollection),
    ("3d", "contour", Axes3D.contour, None),
    ("3d", "contourf", Axes3D.contourf, None),
    ("3d", "tricontour", Axes3D.tricontour, None),
    ("3d", "tricontourf", Axes3D.tricontourf, None),
    ("3d", "quiver", Axes3D.quiver, collections.LineCollection),
    ("3d", "voxels", Axes3D.voxels, collections.PolyCollection),
    ("3d", "text", Axes3D.text, text.Text),
    ("3d", "text2D", Axes3D.text2D, text.Text),
    ("3d", "view_init", Axes3D.view_init, None),
    ("3d", "set_proj_type", Axes3D.set_proj_type, None),
    ("3d", "set_aspect", Axes3D.set_aspect, None),
    ("3d", "set_box_aspect", Axes3D.set_box_aspect, None),
    ("3d", "set_zlabel", Axes3D.set_zlabel, text.Text),
    ("3d", "set_zlim", Axes3D.set_zlim, None),
    ("3d", "set_zscale", Axes3D.set_zscale, None),
    ("3d", "set_zticks", Axes3D.set_zticks, text.Text),
    ("3d", "invert_zaxis", Axes3D.invert_zaxis, None),
    # what is made apart, and then put on the axes: shapes, a text in a corner, the outline of a text or a line
    ("mpatches", "Rectangle", patches.Rectangle.__init__, patches.Patch),
    ("mpatches", "Circle", patches.Circle.__init__, patches.Patch),
    ("mpatches", "Ellipse", patches.Ellipse.__init__, patches.Patch),
    ("mpatches", "Arc", patches.Arc.__init__, patches.Patch),
    ("mpatches", "Wedge", patches.Wedge.__init__, patches.Patch),
    ("mpatches", "RegularPolygon", patches.RegularPolygon.__init__, patches.Patch),
    ("mpatches", "Polygon", patches.Polygon.__init__, patches.Patch),
    ("mpatches", "FancyBboxPatch", patches.FancyBboxPatch.__init__, patches.Patch),
    ("mpatches", "FancyArrowPatch", patches.FancyArrowPatch.__init__, patches.Patch),
    ("offsetbox", "AnchoredText", offsetbox.AnchoredText.__init__, None),
    ("patheffects", "withStroke", patheffects.withStroke.__init__, None),
    # of the toolkit axes_grid1: Axes put beside or inside others, and what tells a size or a direction
    ("inset_locator", "zoomed_inset_axes", inset_locator.zoomed_inset_axes, None),
    ("inset_locator", "mark_inset", inset_locator.mark_inset, patches.Patch),
    ("divider", "append_axes", axes_divider.AxesDivider.append_axes, None),
    ("anchored_artists", "AnchoredSizeBar", anchored_artists.AnchoredSizeBar.__init__, None),
    ("anchored_artists", "AnchoredDirectionArrows", anchored_artists.AnchoredDirectionArrows.__init__, None),
    ("axis", "set_major_formatter", axis.Axis.set_major_formatter, None),
    ("axis", "set_minor_formatter", axis.Axis.set_minor_formatter, None),
    ("axis", "set_tick_params", axis.Axis.set_tick_params, None),
]
CONTOURS_LEAVE_OUT = ("X", "Y", "x", "y", "Z", "z", "triangulation", "triangles", "mask", "data", "xunits", "yunits", "clip_path", "rasterized", "contour_set")
# Keywords that a call hands on, and its signature does not name: those of another function, or those its docstring names.
HANDED_ON = {
    "clabel": lambda: keyword_only(contour.ContourLabeler.clabel),
    "quiverkey": lambda: keyword_only(quiver.QuiverKey.__init__),
    "colorbar": lambda: documented(Figure.colorbar, "mappable", "cax", "ax", "use_gridspec", "colorbar"),
    "contour": lambda: documented(Axes.contour, *CONTOURS_LEAVE_OUT, "hatches"),
    "contourf": lambda: documented(Axes.contourf, *CONTOURS_LEAVE_OUT, "linewidths", "linestyles", "negative_linestyles"),
    "tricontour": lambda: documented(Axes.tricontour, *CONTOURS_LEAVE_OUT, "hatches"),
    "tricontourf": lambda: documented(Axes.tricontourf, *CONTOURS_LEAVE_OUT, "linewidths", "linestyles"),
    "quiver": lambda: documented(Axes.quiver, "X", "Y", "U", "V", "C", "data") + mapped(),
    "barbs": lambda: documented(Axes.barbs, "X", "Y", "U", "V", "C", "data", "barbs") + mapped(),
    "hist2d": lambda: mapped(),
    "matshow": lambda: [{**p, "positional": False} for p in parameters(Axes.imshow) if p["name"] not in ("X", "aspect", "origin", "data")],
    "withStroke": lambda: [{"name": "linewidth", "positional": False, "valid": "float", "kind": "number"},
                           {"name": "foreground", "positional": False, "valid": ":mpltype:`color`", "kind": "colour"},
                           {"name": "alpha", "positional": False, "valid": "float", "kind": "number"}],
    "AnchoredText": lambda: [{"name": "frameon", "positional": False, "valid": "bool", "default": True, "kind": "bool"}],
    "locator_params": lambda: [{"name": "nbins", "positional": False, "valid": "int", "kind": "integer"}],
}
GRID_LINES = ("rcount", "ccount", "rstride", "cstride")
HANDED_ON_3D = {
    "plot_surface": lambda: documented_of(Axes3D.plot_surface, *GRID_LINES, "color", "cmap", "facecolors", "shade"),
    "plot_wireframe": lambda: documented_of(Axes3D.plot_wireframe, *GRID_LINES),
    "plot_trisurf": lambda: documented_of(Axes3D.plot_trisurf, "cmap", "shade"),
    "contour": lambda: HANDED_ON["contour"](),
    "contourf": lambda: HANDED_ON["contourf"](),
    "tricontour": lambda: HANDED_ON["tricontour"](),
    "tricontourf": lambda: HANDED_ON["tricontourf"](),
}
# What each call draws, argument by argument: what an editor fills with a column, an expression or typed values.
# (name, what it is: "rows", a value for each row; "sample", values of any number; "samples", one or more of those, in a list;
# "each", a value for each of the samples; "edges", one more than the rows; "matrix"; "mesh", a matrix with the place of each cell of one; "pairs"; "point", two values; "one", a single value.) The names of *args are the docstring's. "?": may be left out; "<": may be left out, and those
# after it then move to its place, as X and Y in contour([X, Y,] Z); "*": may be left out, and is one of the *args.
XY = [("x", "rows"), ("y", "rows")]
CURVE = [("x", "rows", "<"), ("y", "rows")]
FIELD = [("X", "rows", "<"), ("Y", "rows", "<")]
ROLES = {
    "plot": CURVE, "loglog": CURVE, "semilogx": CURVE, "semilogy": CURVE, "step": XY, "fill": XY, "triplot": XY,
    "scatter": XY + [("s", "rows", "?"), ("c", "rows", "?")],
    "errorbar": XY + [("yerr", "rows", "?"), ("xerr", "rows", "?")],
    "fill_between": [("x", "rows"), ("y1", "rows"), ("y2", "rows", "?"), ("where", "rows", "?")],
    "fill_betweenx": [("y", "rows"), ("x1", "rows"), ("x2", "rows", "?"), ("where", "rows", "?")],
    "bar": [("x", "rows"), ("height", "rows"), ("width", "rows", "?"), ("bottom", "rows", "?"), ("xerr", "rows", "?"), ("yerr", "rows", "?"),
            ("tick_label", "rows", "?")],
    "barh": [("y", "rows"), ("width", "rows"), ("height", "rows", "?"), ("left", "rows", "?"), ("xerr", "rows", "?"), ("yerr", "rows", "?"),
             ("tick_label", "rows", "?")],
    "grouped_bar": [("heights", "samples"), ("tick_labels", "rows", "?"), ("labels", "each", "?")],
    "stem": [("locs", "rows", "<"), ("heads", "rows")],
    "stairs": [("values", "rows"), ("edges", "edges", "?")],
    "pie": [("x", "rows"), ("explode", "rows", "?"), ("labels", "rows", "?")],
    "hlines": [("y", "rows"), ("xmin", "rows"), ("xmax", "rows")],
    "vlines": [("x", "rows"), ("ymin", "rows"), ("ymax", "rows")],
    "stackplot": [("x", "rows"), ("y", "samples")],
    "eventplot": [("positions", "samples")],
    "broken_barh": [("xranges", "pairs"), ("yrange", "point")],
    "hist": [("x", "samples"), ("weights", "rows", "?")],
    "ecdf": [("x", "sample"), ("weights", "rows", "?")],
    "boxplot": [("x", "samples"), ("tick_labels", "each", "?")],
    "violinplot": [("dataset", "samples")],
    "hist2d": XY + [("weights", "rows", "?")],
    "hexbin": XY + [("C", "rows", "?")],
    "imshow": [("X", "matrix")], "matshow": [("Z", "matrix")], "spy": [("Z", "matrix")],
    "pcolor": FIELD + [("C", "matrix")], "pcolormesh": FIELD + [("C", "matrix")],
    "contour": FIELD + [("Z", "matrix")], "contourf": FIELD + [("Z", "matrix")],
    "tripcolor": XY + [("c", "rows")], "tricontour": XY + [("z", "rows")], "tricontourf": XY + [("z", "rows")],
    "quiver": FIELD + [("U", "rows"), ("V", "rows"), ("C", "rows", "*")],
    "barbs": FIELD + [("U", "rows"), ("V", "rows"), ("C", "rows", "*")],
    "streamplot": XY + [("u", "matrix"), ("v", "matrix")],
    "acorr": [("x", "sample")], "psd": [("x", "sample")], "specgram": [("x", "sample")], "magnitude_spectrum": [("x", "sample")],
    "angle_spectrum": [("x", "sample")], "phase_spectrum": [("x", "sample")], "xcorr": XY, "csd": XY, "cohere": XY,
    "axhline": [("y", "one")], "axvline": [("x", "one")],
    "axhspan": [("ymin", "one"), ("ymax", "one")], "axvspan": [("xmin", "one"), ("xmax", "one")],
    "axline": [("xy1", "point"), ("xy2", "point")],
    "annotate": [("text", "one"), ("xy", "point"), ("xytext", "point", "?")],
    "text": [("x", "one"), ("y", "one"), ("s", "one")], "arrow": [("x", "one"), ("y", "one"), ("dx", "one"), ("dy", "one")],
}
XYZ = [("x", "rows"), ("y", "rows"), ("z", "rows")]
MESH = [("X", "mesh"), ("Y", "mesh"), ("Z", "matrix")]
ROLES_3D = {
    "plot": [("xs", "rows"), ("ys", "rows"), ("zs", "rows")],
    "scatter": [("xs", "rows"), ("ys", "rows"), ("zs", "rows", "?"), ("s", "rows", "?"), ("c", "rows", "?")],
    "stem": XYZ,
    "errorbar": XYZ + [("zerr", "rows"), ("yerr", "rows", "?"), ("xerr", "rows", "?")],
    "bar": [("left", "rows"), ("height", "rows"), ("zs", "rows", "?")],
    "bar3d": XYZ + [("dx", "rows"), ("dy", "rows"), ("dz", "rows")],
    "fill_between": [("x1", "rows"), ("y1", "rows"), ("z1", "rows"), ("x2", "rows"), ("y2", "rows"), ("z2", "rows"), ("where", "rows", "?")],
    "plot_surface": MESH, "plot_wireframe": MESH, "contour": MESH, "contourf": MESH,
    "plot_trisurf": [("X", "rows"), ("Y", "rows"), ("Z", "rows")], "tricontour": XYZ, "tricontourf": XYZ,
    "quiver": [("X", "rows"), ("Y", "rows"), ("Z", "rows"), ("U", "rows"), ("V", "rows"), ("W", "rows")],
    "text": [("x", "one"), ("y", "one"), ("z", "one"), ("s", "one")],
}
# Properties no editor can set from a figure file (objects, callbacks, internal state)
HIDDEN = {"agg_filter", "animated", "clip_box", "clip_path", "figure", "gid", "in_layout", "mouseover", "path_effects",
          "picker", "pickradius", "rasterized", "sketch_params", "snap", "transform", "url", "data", "xdata", "ydata",
          "array", "clim", "cmap", "norm", "colorizer", "offset_transform", "offsets", "paths", "sizes", "verts",
          "verts_and_codes", "segments", "urls", "bbox", "fontproperties", "position", "x", "y", "text", "usetex",
          "parse_math", "wrap", "transform_rotates_text", "rotation_mode", "antialiased", "antialiaseds", "dashes",
          "markevery", "math_fontfamily", "data_bounds", "bounds", "xy", "width", "height", "angle"}


def kind(valid):
    v = valid.strip()
    if re.fullmatch(r"float( or None)?", v):
        return {"kind": "number"}
    if re.fullmatch(r"int( or None)?", v):
        return {"kind": "integer"}
    if v.startswith("bool"):
        return {"kind": "bool"}
    if v.startswith(":mpltype:`color`"):  # (a collection also takes one per item)
        return {"kind": "colour"}
    if v.startswith("float") or v == "array-like or float or None":
        return {"kind": "number"}
    m = re.search(r"\{([^}]*)\}", v)
    if m:
        choices = re.findall(r"'([^']*)'", m.group(1))
        if choices:
            return {"kind": "choice", "choices": choices}
    if v in ("str", "object"):
        return {"kind": "text"}
    return {"kind": "other"}


def plain(v):
    if v is inspect.Parameter.empty:
        return None
    if isinstance(v, (bool, int, float, str)) or v is None:
        return v
    if isinstance(v, (list, tuple)):
        return [plain(x) for x in v]
    return re.sub(r" at 0x[0-9a-f]+", "", repr(v))  # (the same in every run)


def documented_types(function):
    """name -> the type the numpydoc "Parameters" section gives it ("x, y : float" names two)."""
    out = {}
    for line in (inspect.getdoc(function) or "").splitlines():
        m = re.match(r"^(\w+(?:, \w+)*) : (.+)$", line.strip())
        if m:
            for name in m.group(1).split(", "):
                out.setdefault(name, m.group(2).strip())
    return out


def parameters(function):
    types = documented_types(function)
    out = []
    for p in inspect.signature(function).parameters.values():
        if p.name in ("self", "parent") or (function is table.table and p.name == "ax") or p.kind in (p.VAR_POSITIONAL, p.VAR_KEYWORD):
            continue
        entry = {"name": p.name, "positional": p.kind in (p.POSITIONAL_ONLY, p.POSITIONAL_OR_KEYWORD)}
        if p.name in types:
            entry["valid"] = types[p.name]
            entry.update(kind(types[p.name]))
        if p.default is not inspect.Parameter.empty:
            entry["default"] = plain(p.default)
        else:
            entry["required"] = True
        out.append(entry)
    return out


def keyword_only(function):
    names = {p.name for p in inspect.signature(function).parameters.values() if p.kind is p.KEYWORD_ONLY}
    return [p for p in parameters(function) if p["name"] in names]


def documented(function, *leave_out):
    return [{"name": name, "positional": False, "valid": valid, **kind(valid)} for name, valid in documented_types(function).items() if name not in leave_out]


def documented_of(function, *names):
    return [p for p in documented(function) if p["name"] in names]


def mapped():
    """What a collection takes for the colours of its values."""
    return [{**p, "positional": False} for p in parameters(Axes.pcolormesh) if p["name"] in ("cmap", "norm", "vmin", "vmax")]


def roles(name, function, table):
    signature = list(inspect.signature(function).parameters.values())[1:]
    names = [p.name for p in signature]
    var = any(p.kind is p.VAR_POSITIONAL for p in signature)
    out = []
    for at, (role, shape, *left) in enumerate(table[name]):
        entry = {"name": role, "shape": shape}
        known = signature[names.index(role)] if role in names else None
        # by its place: *args, or a parameter that may be given so; the others by name
        if known is not None or not var or "?" in left:
            assert known is not None or any(p.kind is p.VAR_KEYWORD for p in signature), (name, role)
            entry["keyword"] = True
        if (known is None and var and "?" not in left) or (known is not None and known.kind is known.POSITIONAL_OR_KEYWORD):
            place = at if known is None else names.index(role)
            assert place == at or "?" in left, (name, role)
            if place == at:
                entry["position"] = place
        if not left:
            entry["required"] = True
        if "<" in left:
            entry["leading"] = True
        out.append(entry)
    return out


def properties(cls):
    ins = artist.ArtistInspector(cls)
    aliases = ins.aliasd
    out = []
    for name in sorted(ins.get_setters()):
        if name in HIDDEN:
            continue
        valid = ins.get_valid_values(name)
        entry = {"name": name, "valid": valid, **kind(valid)}
        if name in aliases:
            entry["aliases"] = sorted(aliases[name])
        out.append(entry)
    return out


def main():
    calls = []
    for on, name, function, cls in CALLS:
        handed, drawn = (HANDED_ON_3D, ROLES_3D) if on == "3d" else (HANDED_ON, ROLES if on == "axes" else {})
        entry = {"on": on, "call": name, "parameters": parameters(function) + (handed[name]() if name in handed else [])}
        if name in drawn:
            entry["roles"] = roles(name, function, drawn)
        if cls is not None:
            entry["artist"] = cls.__name__
            own = {p["name"] for p in entry["parameters"]}
            entry["properties"] = [p for p in properties(cls) if p["name"] not in own]
        calls.append(entry)
    document = {
        "_provenance": [
            "Derived from Matplotlib 3.11.2: the signatures of the calls and the setters, aliases and valid values",
            "of the artists (matplotlib.artist.ArtistInspector), written by tools/oracle/make_schema.py.",
            "Copyright (c) 2012- Matplotlib Development Team; All Rights Reserved",
            "Licence: LICENSES/Matplotlib.txt. Changes: licensing/changes/matplotlib.md",
        ],
        "calls": calls,
    }
    (ROOT / "data" / "schema.json").write_text(json.dumps(document, indent=1, ensure_ascii=False) + "\n")
    n = sum(len(c["parameters"]) + len(c.get("properties", [])) for c in calls)
    for on, drawn in (("axes", ROLES), ("3d", ROLES_3D)):
        assert set(drawn) == {c["call"] for c in calls if "roles" in c and c["on"] == on}
    print(len(calls), "calls,", n, "parameters and properties")


if __name__ == "__main__":
    main()
