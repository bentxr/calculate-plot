#!/usr/bin/env python3
"""Matplotlib's own image tests as a conformance count for calculate-plot.

Phase 1: every image_comparison test of matplotlib 3.11.2 with a PNG baseline runs under pytest as
matplotlib runs it (its fixtures, styles and test settings), one test module per process. A recorder
notes the calls the test makes on pyplot, on figures, axes and axes' axis, and on the artists those
calls return, and writes them as a figure file with the rcParams the test draws with (savefig's
keywords as savefig.* settings), and its changes of the rcParams between calls. What the recorder cannot write (a call on an object no recorded call
made, an argument that is no plain value) makes the test "not recorded". Of a test with several figures each is
written with the calls that are its own; a colormap, a norm, a triangulation or a grid no recorded call made is written
as the call that makes it as it is when it is used, and a masked array as floats, not a number where masked.
Tests that draw their texts as placeholders draw them as texts here (entry "real text"), so those meet no baseline.
Phase 2: each figure file is drawn by cplot and, as a check of the recording, by matplotlib from the
exported script; both are compared at tolerance 0 (matplotlib.testing.compare.compare_images) with the
image matplotlib drew for the test, and cplot's also with the baseline (which matplotlib itself may
meet only within the test's tolerance).

  MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/conformance.py build/native/cplot \\
      --baselines DIR [--phase2-only] [test_module ...]

The baseline images are not in the wheel: --baselines names lib/matplotlib/tests/baseline_images of
matplotlib 3.11.2's source distribution, linked into the venv's matplotlib/tests as baseline_images
(matplotlib.tests does not load without them). The tests of mpl_toolkits.mplot3d are the modules test_axes3d and test_art3d, whose
baselines are lib/mpl_toolkits/mplot3d/tests/baseline_images: a run of their own; so are those of axes_grid1 and of axisartist.
Results: build/conformance/results.json and a summary on standard output.
"""
import argparse
import collections
import concurrent.futures
import datetime
import functools
import json
import math
import os
import pathlib
import re
import resource
import shutil
import subprocess
import sys
import threading

import pytest

ROOT = pathlib.Path(__file__).resolve().parents[2]
WORK = ROOT / "build" / "conformance"
MEMORY = 4 * 1024 ** 3  # every matplotlib process: a test may ask for far more and be killed

# ---------------------------------------------------------------------------------------------------
# The recorder (phase 1, inside pytest)


class NotRecorded(Exception):
    pass


_depth = threading.local()
ACTIVE = None  # the Recorder of the running test, if any


def plain(v, names):
    """A value as a figure file writes it."""
    import numpy as np
    from matplotlib.artist import Artist
    from matplotlib.colorbar import Colorbar
    from matplotlib.colorizer import _ScalarMappable
    from matplotlib.container import Container
    from matplotlib.path import Path
    from matplotlib.patheffects import AbstractPathEffect
    from matplotlib.ticker import TickHelper
    from matplotlib.transforms import CompositeAffine2D, CompositeGenericTransform, Transform
    if id(v) in names and isinstance(v, (AbstractPathEffect, Artist, Colorbar, Container, list, Path, TickHelper, Transform, *made_on_use())):
        return {"$ref": names[id(v)]}
    if id(v) in names and type(v).__module__.startswith("mpl_toolkits."):
        return {"$ref": names[id(v)]}
    if isinstance(v, type) and v in axes_classes():
        return {"$ref": axes_classes()[v]}
    if registered_colormap(v):
        return v.name
    if type(v) is _ScalarMappable and id(v) in names:
        return {"$ref": names[id(v)]}
    for name in ("mean", "sum", "max", "min", "median"):
        if v is getattr(np, name):
            return {"$func": f"np.{name}"}
    if v is len:
        return {"$func": "len"}
    if isinstance(v, (CompositeGenericTransform, CompositeAffine2D)):
        return {"$add": [plain(v._a, names), plain(v._b, names)]}
    if isinstance(v, Container):
        raise NotRecorded("a container no recorded call made")
    if isinstance(v, dict) and all(isinstance(k, str) for k in v):
        return {"$dict": {k: plain(x, names) for k, x in v.items()}}
    if isinstance(v, dict) and all(isinstance(k, (int, float)) for k in v):
        return {"$dict": [[plain(k, names), plain(x, names)] for k, x in v.items()]}
    if v is None or isinstance(v, (bool, str)):
        return v
    if isinstance(v, (np.bool_,)):
        return bool(v)
    if isinstance(v, (int, np.integer)):
        return int(v)
    if isinstance(v, (float, np.floating)):
        f = float(v)
        if math.isnan(f):
            return {"$float": "nan"}
        if math.isinf(f):
            return {"$float": "inf" if f > 0 else "-inf"}
        return f
    if isinstance(v, np.ma.MaskedArray):
        if v.dtype.kind not in "biuf":
            raise NotRecorded(f"a masked array of {v.dtype}")
        if v.dtype.kind == "b":  # (np.asarray(where, dtype=bool) reads the data; what is masked is masked in the values too)
            return plain(np.asarray(v), names)
        return plain(v.astype(float).filled(np.nan), names)
    if isinstance(v, KeptArray):
        return {"$array": {"dtype": v.array.dtype.name, "data": plain(v.array, names)}}
    if isinstance(v, datetime.datetime) and v.tzinfo is None:
        return {"$datetime": v.isoformat()}
    if isinstance(v, datetime.timedelta):
        return {"$timedelta": [v.days, v.seconds, v.microseconds]}
    if isinstance(v, np.ndarray) and v.dtype.kind in "mM" and v.ndim and np.datetime_data(v.dtype)[0] in TIME_UNITS \
            and np.datetime_data(v.dtype)[1] == 1:
        data = np.datetime_as_string(v) if v.dtype.kind == "M" else np.where(np.isnat(v), "NaT", v.astype("int64").astype(object))
        return {"$array": {"dtype": v.dtype.name, "data": data.tolist()}}
    if isinstance(v, np.ndarray) and v.dtype.kind == "U":
        return plain(v.tolist(), names)
    if isinstance(v, np.ndarray) and v.dtype == object and v.ndim and all(isinstance(x, Artist) for x in v.flat):
        return [plain(x, names) for x in v.flat]  # (of Axes, for a colorbar's ax: read as the flat list)
    if isinstance(v, np.ndarray):
        if v.dtype.kind not in "biuf":
            raise NotRecorded(f"an array of {v.dtype}")
        return [plain(x, names) for x in v.tolist()] if v.ndim else plain(v.item(), names)
    if isinstance(v, tuple):
        return {"$tuple": [plain(x, names) for x in v]}
    if isinstance(v, slice):
        return {"$slice": [plain(x, names) for x in (v.start, v.stop, v.step)]}
    if isinstance(v, (list, range)):
        return [plain(x, names) for x in v]
    if id(v) in names:
        raise NotRecorded(f"an object as an argument ({type(v).__name__})")
    raise NotRecorded(f"an argument of type {type(v).__module__}.{type(v).__qualname__}")


def made_on_use():
    """The classes whose objects Recorder.make_objects writes when a call uses them."""
    from matplotlib.colors import Colormap, Normalize
    from matplotlib.gridspec import SubplotSpec
    from matplotlib.tri import Triangulation
    return Colormap, Normalize, SubplotSpec, Triangulation


@functools.cache
def axes_classes():
    from mpl_toolkits import axisartist
    from mpl_toolkits.axisartist import floating_axes
    return {axisartist.Axes: "axisartist.Axes", axisartist.AxesZero: "axisartist.AxesZero", axisartist.HostAxes: "axisartist.HostAxes",
            floating_axes.FloatingAxes: "floating_axes.FloatingAxes"}


def registered_colormap(v):
    import matplotlib
    from matplotlib.colors import Colormap
    return isinstance(v, Colormap) and v.name in matplotlib.colormaps and v == matplotlib.colormaps[v.name]


TIME_UNITS = {"D", "h", "m", "s", "ms", "us", "ns"}


class KeptArray:
    """An array for a parameter that takes no lists: written as an array."""

    def __init__(self, array):
        self.array = array


def kept(v):
    import numpy as np
    if isinstance(v, np.ma.MaskedArray) and v.ndim and v.dtype.kind == "f":
        v = np.ma.filled(v, np.nan)
    return KeptArray(v) if isinstance(v, np.ndarray) and not isinstance(v, np.ma.MaskedArray) and v.ndim else v


def columns(v):
    import numpy as np
    return list(v.T) if isinstance(v, np.ndarray) and v.ndim == 2 else v


def rc_value(key, v, names=None):
    from cycler import Cycler
    if isinstance(v, Cycler):
        parts = ", ".join(f"{k}={list(vs)!r}" for k, vs in v.by_key().items())
        return f"cycler({parts})"
    if key == "path.effects":  # (by their names, if they have them)
        return [{"$ref": (names or {}).get(id(e), "?")} for e in v]
    return plain(v, {})


def rc_now(names=None):
    import matplotlib
    return {k: rc_value(k, matplotlib.rcParams[k], names) for k in matplotlib.rcParams if k != "backend"}


class Recorder:
    def __init__(self):
        self.calls = []
        self.names = {}       # id(object) -> its name in the figure file
        self.keep = []        # the named objects, so that their ids stay theirs
        self.used = set()     # names a call was made on
        self.counter = collections.Counter()
        self.problem = None
        self.matrices = {}    # id(Affine2D) -> its matrix when its call was written
        self.rc = None        # the rcParams as the last call found them
        self.first_rc = None  # and the first one

    def fail(self, why):
        if self.problem is None:
            self.problem = why

    def name(self, obj, prefix):
        if id(obj) in self.names:
            return self.names[id(obj)]
        self.counter[prefix] += 1
        n = f"{prefix}{self.counter[prefix]}"
        self.names[id(obj)] = n
        self.keep.append(obj)
        return n

    def note_rc(self):
        """What changed in the rcParams since the last call, as a call of its own."""
        rc = rc_now(self.names)
        if self.rc is None:
            self.first_rc = rc
        elif rc != self.rc:
            changed = {k: rc[k] for k in rc if rc[k] != self.rc[k]}
            if {"$ref": "?"} in changed.get("path.effects", []):
                self.fail("path effects in the rcParams that no recorded call made")
            self.calls.append({"on": "plt.rcParams", "call": "update", "args": [{"$dict": changed}], "kwargs": {}})
        self.rc = rc

    def name_paths(self, values):
        """A call of mpath.Path for each path among the arguments of a call that has no name yet."""
        from matplotlib.path import Path
        for v in values:
            if isinstance(v, (list, tuple)):
                self.name_paths(v)
            if not isinstance(v, Path) or id(v) in self.names:
                continue
            if v._interpolation_steps != 1:
                raise NotRecorded("a path with interpolation steps")
            args = [plain(v.vertices, self.names)] + ([] if v.codes is None else [plain(v.codes, self.names)])
            self.calls.append({"on": "mpath", "call": "Path", "args": args, "kwargs": {}, "_as": self.name(v, "path")})

    def make_transforms(self, values):
        """The calls that make the transforms among the arguments of a call that have no name yet."""
        from matplotlib import transforms as mt
        for v in values:
            if isinstance(v, (list, tuple)):
                self.make_transforms(v)
            if not isinstance(v, mt.Transform):
                continue
            matrix = v.get_matrix().tolist() if type(v) is mt.Affine2D else None
            if id(v) in self.names and (matrix is None or self.matrices.get(id(v), matrix) == matrix):
                continue
            if isinstance(v, (mt.CompositeGenericTransform, mt.CompositeAffine2D)):
                self.make_transforms([v._a, v._b])  # (written as their sum)
                continue
            if matrix is not None:
                self.names.pop(id(v), None)  # (changed since: made anew as it is now)
                self.matrices[id(v)] = matrix
                method, args = "Affine2D", [{"$array": {"dtype": "float64", "data": matrix}}]
            elif type(v) is mt.IdentityTransform:
                method, args = "IdentityTransform", []
            elif isinstance(v, (mt.BlendedGenericTransform, mt.BlendedAffine2D)):
                self.make_transforms([v._x, v._y])
                method, args = "blended_transform_factory", [plain(v._x, self.names), plain(v._y, self.names)]
            elif type(v).__name__ == "PolarTransform" and v._axis is None:
                self.calls.append({"on": "PolarAxes", "call": "PolarTransform", "args": [], "kwargs": {}, "_as": self.name(v, "transform")})
                continue
            elif type(v) is mt.ScaledTranslation:
                self.make_transforms([v._scale_trans])
                method, args = "ScaledTranslation", [*map(float, v._t), plain(v._scale_trans, self.names)]
            else:
                raise NotRecorded(f"a transform of type {type(v).__qualname__}")
            self.use_references(args)
            self.calls.append({"on": "mtransforms", "call": method, "args": args, "kwargs": {}, "_as": self.name(v, "transform")})

    def make_objects(self, values):
        """The calls that make the colormaps, norms, triangulations and grids among the arguments that have no name yet."""
        from matplotlib import colors as mc
        from matplotlib.gridspec import SubplotSpec
        from matplotlib.tri import Triangulation
        for v in values:
            if isinstance(v, (list, tuple)):
                self.make_objects(v)
            if not isinstance(v, made_on_use()) or registered_colormap(v):
                continue
            if isinstance(v, SubplotSpec):  # (a new object each time: its place in its grid)
                self.names[id(v)] = self.place(v)
                self.keep.append(v)
                continue
            if id(v) in self.names:
                continue
            on, kwargs, method = "colors", {}, type(v).__name__
            if isinstance(v, mc.Colormap) and v.colorbar_extend:
                raise NotRecorded("a colormap with a colorbar_extend of its own")
            if isinstance(v, mc.Colormap) and not self.made_alike(v):  # (with_alpha: its colours are not its makers')
                method, kwargs = "ListedColormap", {"colors": v._lut[:v.N], "name": v.name}
            elif type(v) is mc.ListedColormap:
                kwargs = {"colors": v.colors, "name": v.name}
            elif type(v) is mc.LinearSegmentedColormap:
                kwargs = {"name": v.name, "segmentdata": v._segmentdata, "N": v.N, "gamma": v._gamma}
            elif isinstance(v, Triangulation) and type(v) is Triangulation:
                on, kwargs = "mtri", {"x": v.x, "y": v.y, "triangles": v.triangles}
                if v.mask is not None:
                    kwargs["mask"] = v.mask
            elif type(v) in (mc.Normalize, mc.LogNorm):
                kwargs = {"vmin": v.vmin, "vmax": v.vmax, "clip": v.clip}
            elif type(v) is mc.TwoSlopeNorm:
                kwargs = {"vcenter": v.vcenter, "vmin": v.vmin, "vmax": v.vmax}
            elif type(v) is mc.PowerNorm:
                kwargs = {"gamma": v.gamma, "vmin": v.vmin, "vmax": v.vmax, "clip": v.clip}
            elif type(v) is mc.BoundaryNorm:
                kwargs = {"boundaries": v.boundaries, "ncolors": v.Ncmap, "clip": v.clip, "extend": v.extend}
            else:
                raise NotRecorded(f"an object of type {type(v).__qualname__}")
            if isinstance(v, mc.Colormap):
                bad, under, over = v._rgba_bad, v._rgba_under, v._rgba_over
                kwargs.update({k: c for k, c in (("bad", bad), ("under", under), ("over", over)) if c is not None})
            written = {k: plain(x, self.names) for k, x in kwargs.items()}
            self.calls.append({"on": on, "call": method, "args": [], "kwargs": written, "_as": self.name(v, "object")})

    @staticmethod
    def made_alike(v):
        """Whether the constructor's arguments a colormap keeps give its colours."""
        from matplotlib import colors as mc
        if type(v) is mc.ListedColormap:
            new = mc.ListedColormap(v.colors, v.name)
        elif type(v) is mc.LinearSegmentedColormap:
            new = mc.LinearSegmentedColormap(v.name, v._segmentdata, v.N, v._gamma)
        else:
            return False
        new._ensure_inited()
        v._ensure_inited()
        return new.N == v.N and bool((new._lut[:v.N] == v._lut[:v.N]).all())

    def place(self, spec):
        """A SubplotSpec as the cells of its grid, which a call makes if it has no name."""
        from matplotlib.gridspec import GridSpec, GridSpecFromSubplotSpec
        grid = spec.get_gridspec()
        if id(grid) not in self.names:
            shape = {"nrows": grid.nrows, "ncols": grid.ncols, "width_ratios": grid.get_width_ratios(),
                     "height_ratios": grid.get_height_ratios()}
            if type(grid) is GridSpecFromSubplotSpec:
                on, call = self.place(grid._subplot_spec), "subgridspec"
                shape.update({k: v for k, v in (("wspace", grid._wspace), ("hspace", grid._hspace)) if v is not None})
            elif type(grid) is GridSpec:
                import matplotlib.pyplot as plt
                on, call = self.name_of(grid.figure if grid.figure is not None else plt.gcf()), "add_gridspec"
                shape.update({k: getattr(grid, k) for k in ("left", "right", "top", "bottom", "wspace", "hspace") if getattr(grid, k) is not None})
            else:
                raise NotRecorded(f"a grid of type {type(grid).__qualname__}")
            if on is None:
                raise NotRecorded("a grid of a figure no recorded call made")
            self.use(on)
            self.calls.append({"on": on, "call": call, "args": [], "kwargs": {k: plain(v, self.names) for k, v in shape.items()},
                               "_as": self.name(grid, "grid")})
        cells = [f"{r.start}" if len(r) == 1 else f"{r.start}:{r.stop}" for r in (spec.rowspan, spec.colspan)]
        return f"{self.names[id(grid)]}[{', '.join(cells)}]"

    def name_transforms(self, owner, n):
        for attribute in ("transData", "transAxes", "transFigure", "transSubfigure", "dpi_scale_trans"):
            t = getattr(owner, attribute, None)
            if t is not None:
                self.names.setdefault(id(t), f"{n}.{attribute}")
                self.keep.append(t)

    def before(self, name, receiver, args, kwargs, module=None):
        if self.problem:
            return None
        self.note_rc()
        call = {}
        if module is not None:
            call["on"] = module
        elif receiver is not None:
            on = self.name_of(receiver)
            if on is None:
                self.fail(f"{type(receiver).__name__}.{name} on an object no recorded call made")
                return None
            call["on"] = on
            self.use(on)
        call["call"] = name
        if name in ("hist", "boxplot", "violinplot"):  # (they read an array by columns and a list by rows)
            args = [columns(a) for a in args]
            kwargs = {k: columns(v) for k, v in kwargs.items()}
        if name in ("QuadMesh", "FillBetweenPolyCollection"):
            args = [kept(a) for a in args]
            kwargs = {k: kept(v) if k in ("coordinates", "t", "f1", "f2") else v for k, v in kwargs.items()}
        if getattr(receiver, "name", None) == "3d":  # (some of its methods take arrays only)
            args = [kept(a) for a in args]
            kwargs = {k: kept(v) for k, v in kwargs.items()}
        if name == "streamplot":
            args = [kept(a) for a in args]
            kwargs = {k: kept(v) if k in ("x", "y", "u", "v", "linewidth", "color") else v for k, v in kwargs.items()}
        try:
            self.name_paths([*args, *kwargs.values()])
            self.name_patches([*args, *kwargs.values()])
            self.make_transforms([*args, *kwargs.values()])
            self.make_objects([*args, *kwargs.values()])
            call["args"] = [plain(a, self.names) for a in args]
            call["kwargs"] = {k: plain(v, self.names) for k, v in kwargs.items()}
        except NotRecorded as e:
            self.fail(f"{name}: {e}")
            return None
        self.use_references([call["args"], call["kwargs"]])
        self.calls.append(call)
        return call

    def name_patches(self, values):
        """The patches that are parts of what has a name (ax.patch)."""
        from matplotlib.patches import Patch
        for v in values:
            if isinstance(v, Patch) and id(v) not in self.names and (on := self.part_of_a_named_object(v)):
                self.names[id(v)] = on
                self.keep.append(v)

    def raised(self, call):
        """A call that raised (the test expects it) is not one of the figure's."""
        if call is not None and self.calls and self.calls[-1] is call:
            self.calls.pop()

    def use(self, reference):
        self.used.add(reference.split("[")[0].split(".")[0])

    def use_references(self, v):
        if isinstance(v, dict):
            if isinstance(v.get("$ref"), str):
                self.use(v["$ref"])
            for x in v.values():
                self.use_references(x)
        elif isinstance(v, list):
            for x in v:
                self.use_references(x)

    def name_of(self, obj):
        """An object's name: its own, or as a part of a named object, of its Axes or of pyplot's current figure."""
        from matplotlib.figure import Figure
        if id(obj) in self.names:
            return self.names[id(obj)]
        if type(obj).__name__ == "AxisDict":  # (ax.axis of an axisartist Axes)
            on = self.name_of(obj.axes)
            return on and f"{on}.axis"
        on = self.part_of_a_named_object(obj)
        if on is None and type(obj) is Figure and getattr(obj, "number", None) is not None:  # (pyplot's: of several each is written alone)
            self.calls.append({"call": "gcf", "args": [], "kwargs": {}, "_as": self.name(obj, "fig"), "_fig": id(obj)})
            on = self.names[id(obj)]
        if on is None:
            for owner in (getattr(obj, "axes", None), getattr(obj, "figure", None)):
                if owner is None or owner is obj or isinstance(owner, list):
                    continue
                name = self.name_of(owner)
                path = next((path for path, a in self.parts(owner).items() if a is obj), None) if name else None
                if path:
                    return f"{name}.{path}"
        return on

    def part_of_a_named_object(self, obj):
        """The attribute of a named Axes, figure or container that an artist is, if it is one."""
        for owner in self.keep:
            on = self.names.get(id(owner))
            if on is None:
                continue
            for path, a in self.parts(owner).items():
                if a is obj:
                    return f"{on}.{path}"
        return None

    def parts(self, owner):
        """The artists that are attributes of an object, by their names in it."""
        from matplotlib.axes import Axes
        from matplotlib.colorbar import Colorbar
        from matplotlib.container import Container
        from matplotlib.figure import FigureBase
        from matplotlib.legend import Legend
        from matplotlib.text import Annotation
        if isinstance(owner, Axes):
            paths = {"xaxis": owner.xaxis, "yaxis": owner.yaxis, "xaxis.label": owner.xaxis.label, "yaxis.label": owner.yaxis.label,
                     "xaxis.offsetText": owner.xaxis.offsetText, "yaxis.offsetText": owner.yaxis.offsetText,
                     **{f"spines.{k}": s for k, s in owner.spines.items()}, "title": owner.title, "patch": owner.patch, "legend_": owner.legend_}
            for k, line in getattr(owner, "_axislines", {}).items():
                if hasattr(line, "major_ticks"):
                    paths[f'axis["{k}"]'] = line
                    paths.update({f'axis["{k}"].{part}': getattr(line, part) for part in ("major_ticks", "minor_ticks", "major_ticklabels", "minor_ticklabels", "label", "line", "offsetText") if hasattr(line, part)})
            if owner.name == "3d":
                paths.update({"zaxis": owner.zaxis, "zaxis.label": owner.zaxis.label, "zaxis.offsetText": owner.zaxis.offsetText})
            for kind in ("lines", "patches", "collections", "images", "texts"):
                paths.update({f"{kind}[{i}]": a for i, a in enumerate(getattr(owner, kind))})
        elif isinstance(owner, FigureBase):
            paths = {"patch": owner.patch, **{f"axes[{i}]": a for i, a in enumerate(owner.axes)}, **{f"texts[{i}]": a for i, a in enumerate(owner.texts)}}
        elif isinstance(owner, Colorbar):
            paths = {"ax": owner.ax, "outline": owner.outline}
        elif isinstance(owner, Annotation):
            paths = {"arrow_patch": owner.arrow_patch}
        elif isinstance(owner, Legend):
            paths = {"legendPatch": owner.legendPatch}
        elif isinstance(owner, Container):
            paths = {"errorbar": getattr(owner, "errorbar", None)}
        else:
            return {}
        return paths

    def name_items(self, items, on):
        """Names for the artists in a list, a tuple or a container, by their places in it."""
        from matplotlib.artist import Artist
        from matplotlib.container import Container
        for i, a in enumerate(items):
            if isinstance(a, (Artist, Container)) or (isinstance(a, (list, tuple)) and a):
                self.names.setdefault(id(a), f"{on}[{i}]")
                self.keep.append(a)
            if isinstance(a, (list, tuple)):
                self.name_items(a, f"{on}[{i}]")

    def figure_of(self, receiver, call):
        """The figure a call belongs to (its id): its receiver's, or pyplot's current one; None for an object of no figure yet."""
        import matplotlib.pyplot as plt
        from matplotlib.colorbar import Colorbar
        if "on" in call and receiver is None:
            return None  # (a class of a module)
        if receiver is None:
            return id(plt.gcf()) if plt.get_fignums() else None
        if isinstance(receiver, Colorbar):
            receiver = receiver.ax
        get = getattr(receiver, "get_figure", None)
        figure = get(root=True) if get else None
        return id(figure) if figure is not None else None

    def calls_of(self, fig, more):
        """The calls of one of several figures, and the names they use: its own, and those that make what they use; `more` calls follow them."""
        def base(name):
            return name.split("[")[0].split(".")[0]
        mine, used, made = [], set(), set()
        everything, self.used = self.used, used
        try:
            for c in more:
                self.use(c["on"])
            for c in reversed(self.calls):
                names = c.get("_as")
                names = names if isinstance(names, list) else [names]
                rc = c.get("on") == "plt.rcParams"
                needed = any(n in used for n in names if n) or ("on" in c and base(c["on"]) in used)
                if not rc and c.get("_fig") != id(fig) and not (c.get("_fig") is None and needed):
                    continue
                if c.get("_getter") and not any(n in used for n in names if n):
                    continue
                made.update(n for n in names if n)
                if "on" in c:
                    self.use(c["on"])
                self.use_references([c["args"], c["kwargs"]])
                mine.append(c)
        finally:
            self.used = everything
        missing = used - made - {"plt", "mpl", *MODULE_NAMES}
        if missing:
            raise NotRecorded("a figure that uses objects of another one")
        return mine[::-1], used

    def after(self, call, result, receiver=None):
        if call is None:
            return
        from matplotlib.colorbar import Colorbar
        call["_fig"] = self.figure_of(result if isinstance(result, Colorbar) else receiver, call)  # (its class draws it in its Axes)
        if call["call"] == "xkcd":  # (what it changes is not a change of its own)
            self.rc = rc_now(self.names)
        if call["call"].startswith(("get_", "is_")):
            call["_getter"] = True
            if id(result) in self.names:  # (the object keeps the name it has)
                return
        names = self.result_names(result)
        if names is not None:
            call["_as"] = names

    def result_names(self, result):
        """Names for what a call returns: a figure, axes, artists, or a tuple or array of them."""
        import numpy as np
        from matplotlib.artist import Artist
        from matplotlib.axes import Axes
        from matplotlib.colorbar import Colorbar
        from matplotlib.figure import FigureBase
        from matplotlib.container import Container
        from matplotlib.patheffects import AbstractPathEffect
        from matplotlib.ticker import TickHelper
        if isinstance(result, Container):
            n = self.name(result, "container")
            self.name_items(result, n)
            return n
        if isinstance(result, tuple):
            parts = [self.result_names(r) for r in result]
            if not any(isinstance(p, str) for p in parts):
                return None
            for i, p in enumerate(parts):  # (numbers and None have names too, which no call uses)
                if not isinstance(p, str):
                    self.counter["value"] += 1
                    parts[i] = f"value{self.counter['value']}"
            return parts
        if isinstance(result, Colorbar):
            return self.name(result, "colorbar")
        if isinstance(result, AbstractPathEffect):
            return self.name(result, "effect")
        if isinstance(result, FigureBase):
            n = self.name(result, "fig")
            self.name_transforms(result, n)
            return n
        if isinstance(result, Axes):
            n = self.name(result, "ax")
            self.name_transforms(result, n)
            return n
        if isinstance(result, np.ndarray) and result.dtype == object and result.size \
                and (all(isinstance(a, Axes) for a in result.flat) or all(isinstance(a, FigureBase) for a in result.flat)):
            n = self.name(result, "axs" if isinstance(result.flat[0], Axes) else "figs")
            for index in np.ndindex(result.shape):
                self.names.setdefault(id(result[index]), f"{n}[{', '.join(map(str, index))}]")
                self.keep.append(result[index])
                self.name_transforms(result[index], self.names[id(result[index])])
            return n
        if isinstance(result, Artist):
            n = self.name(result, "artist")
            for part in ("drawing_area", "size_bar", "txt_label"):  # (of an anchored artist)
                if hasattr(result, part):
                    self.names.setdefault(id(getattr(result, part)), f"{n}.{part}")
            return n
        if isinstance(result, TickHelper):
            return self.name(result, "ticker")
        if type(result).__module__.startswith("mpl_toolkits."):
            n = self.name(result, type(result).__name__.lower())
            for i, a in enumerate(getattr(result, "axes_all", [])):  # (of a grid of Axes)
                self.names.setdefault(id(a), f"{n}[{i}]")
                self.keep.append(a)
                self.name_transforms(a, self.names[id(a)])
                if hasattr(a, "cax"):
                    self.names.setdefault(id(a.cax), f"{n}.cbar_axes[{result.cbar_axes.index(a.cax)}]" if a.cax in result.cbar_axes else f"{n}[{i}].cax")
                    self.keep.append(a.cax)
            return n
        if isinstance(result, list) and result and all(isinstance(a, (Artist, Container, list)) for a in result):
            n = self.name(result, "artists")
            self.name_items(result, n)
            return n
        return None

    def figure_file(self, savefig_kwargs, fig=None, more=()):
        import matplotlib
        rc = {}
        defaults = {k: rc_value(k, matplotlib.rcParamsDefault[k]) for k in matplotlib.rcParamsDefault if k != "backend"}
        self.note_rc()  # (the figure is saved with the rcParams of now)
        for k, v in self.first_rc.items():
            if v != defaults.get(k):
                rc[k] = v
        to_rc = {"dpi": "savefig.dpi", "facecolor": "savefig.facecolor", "edgecolor": "savefig.edgecolor",
                 "pad_inches": "savefig.pad_inches", "transparent": "savefig.transparent"}
        for k, v in savefig_kwargs.items():
            if k == "pad_inches" and v == "layout":
                raise NotRecorded("savefig(pad_inches='layout')")
            if k in to_rc:
                rc[to_rc[k]] = plain(v, {})
            elif k == "bbox_inches" and v == "tight":
                rc["savefig.bbox"] = "tight"
            else:
                raise NotRecorded(f"savefig({k}=...)")
        calls = []
        own, used = self.calls_of(fig, more) if fig is not None else (self.calls, self.used)
        for c in own:
            c = dict(c)
            c.pop("_fig", None)
            names = c.pop("_as", None)
            flat = names if isinstance(names, list) else [names]
            # a getter whose result no call uses is left out: were it to change the figure, the images would differ
            if c.pop("_getter", False) and not any(n in used for n in flat):
                continue
            if names is not None and any(n in used for n in flat):
                c["as"] = names
            if not c["args"]:
                del c["args"]
            if not c["kwargs"]:
                del c["kwargs"]
            calls.append(c)
        return {"version": 1, "rc": rc, "calls": calls}


def recorded(func, receiver_first, name=None):
    name = name or func.__name__  # (Figure.get_axes is a function named axes)
    @functools.wraps(func)
    def wrapper(*args, **kwargs):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0):
            return func(*args, **kwargs)
        if name in ("add_subplot", "add_axes") and len(args) == 2 and type(args[1]) in axes_classes() and id(args[1]) in rec.names:
            _depth.n = 1  # (its constructor was recorded so)
            try:
                return func(*args, **kwargs)
            finally:
                _depth.n = 0
        _depth.n = 1
        try:
            receiver, rest = (args[0], args[1:]) if receiver_first else (None, args)
            call = rec.before(name, receiver, rest, kwargs)
            try:
                result = func(*args, **kwargs)
            except Exception:
                rec.raised(call)
                raise
            rec.after(call, result, receiver)
            return result
        finally:
            _depth.n = 0
    wrapper._calculate_plot_recorded = True
    return wrapper


MODULES = {"matplotlib.patches": "mpatches", "matplotlib.collections": "mcoll", "matplotlib.ticker": "mticker",
           "matplotlib.patheffects": "patheffects", "matplotlib.offsetbox": "offsetbox", "matplotlib.colorbar": "mpl.colorbar",
           "matplotlib.colorizer": "mpl.cm", "matplotlib.lines": "mlines", "matplotlib.text": "mtext", "mpl_toolkits.mplot3d.art3d": "art3d",
           **{f"mpl_toolkits.axes_grid1.{name}": name for name in ("anchored_artists", "axes_divider", "axes_size", "axes_rgb")}, "mpl_toolkits.axes_grid1.axes_grid": "axes_grid1",
           **{f"mpl_toolkits.axisartist.{name}": name for name in ("grid_finder", "angle_helper", "grid_helper_curvelinear", "floating_axes")}}


MODULE_NAMES = {*MODULES.values(), "colors", "mtri", "mpath", "mtransforms", "mdates", "sankey", "inset_locator", "parasite_axes", "PolarAxes", "axisartist"}


def recorded_constructor(cls):
    """cls.__init__ of a class of matplotlib.patches, .collections, .ticker, .patheffects or .offsetbox, recorded as a call on its module."""
    func = cls.__init__

    @functools.wraps(func)
    def wrapper(self, *args, **kwargs):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0) or type(self).__module__ not in MODULES:
            return func(self, *args, **kwargs)
        _depth.n = 1
        try:
            call = rec.before(type(self).__name__.lstrip("_"), None, args, kwargs, MODULES[type(self).__module__])
            func(self, *args, **kwargs)
            rec.after(call, self)
        finally:
            _depth.n = 0
    return wrapper


def recorded_module_function(func, module):
    @functools.wraps(func)
    def wrapper(*args, **kwargs):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0):
            return func(*args, **kwargs)
        _depth.n = 1
        try:
            call = rec.before(func.__name__, None, args, kwargs, module)
            result = func(*args, **kwargs)
            rec.after(call, result, args[0] if args else None)
            return result
        finally:
            _depth.n = 0
    return wrapper


def recorded_assignment(name, prop):
    """A property whose assignment to a named object is recorded as its set_ call, or stops the recording."""
    def assign(self, value):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0) or id(self) not in rec.names or name == "stale":
            return prop.fset(self, value)
        setter = getattr(self, f"set_{name}", None)
        if setter is not None:
            return setter(value)
        rec.fail(f"an assignment to {type(self).__name__}.{name}")
        return prop.fset(self, value)
    return property(prop.fget, assign, prop.fdel, prop.__doc__)


def recorded_drawing(func):
    """canvas.draw(): what a drawing settles (limits, the layout, the texts of the ticks), as the figure's draw_without_rendering."""
    @functools.wraps(func)
    def wrapper(self):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0) or self.is_saving():
            return func(self)
        _depth.n = 1
        try:
            call = rec.before("draw_without_rendering", self.figure, (), {})
            func(self)
            rec.after(call, None, self.figure)
        finally:
            _depth.n = 0
    return wrapper


def recorded_layout(func):
    """LayoutEngine.set of a figure's engine: recorded, once it has been taken, as the figure's set_constrained_layout_pads."""
    @functools.wraps(func)
    def wrapper(self, **kwargs):
        result = func(self, **kwargs)
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0):
            return result
        from matplotlib._pylab_helpers import Gcf
        from matplotlib.layout_engine import ConstrainedLayoutEngine
        owners = [f for f in (m.canvas.figure for m in Gcf.get_all_fig_managers()) if f._layout_engine is self]
        if len(owners) != 1 or not isinstance(self, ConstrainedLayoutEngine):
            rec.fail(f"{type(self).__name__}.set")
            return result
        rec.after(rec.before("set_constrained_layout_pads", owners[0], (), kwargs), None, owners[0])
        return result
    wrapper.__kwdefaults__ = func.__kwdefaults__  # (the engines read the names of their parameters there)
    return wrapper


def install_toolkits():
    """The functions and the classes of axes_grid1 and axisartist (before the classes of artists are listed: theirs are among them)."""
    import inspect
    import mpl_toolkits.axes_grid1 as grid1
    from mpl_toolkits.axes_grid1 import anchored_artists, axes_divider, axes_grid, axes_rgb, axes_size, inset_locator, mpl_axes, parasite_axes
    from mpl_toolkits import axisartist
    from mpl_toolkits.axisartist import angle_helper, floating_axes, grid_finder, grid_helper_curvelinear
    for module, names in ((inset_locator, ("inset_axes", "zoomed_inset_axes", "mark_inset")), (parasite_axes, ("host_subplot", "host_axes")),
                          (axes_divider, ("make_axes_locatable",)), (axes_rgb, ("make_rgb_axes",))):
        for name in names:
            f = recorded_module_function(getattr(module, name), module.__name__.rsplit(".", 1)[1])
            for place in (module, grid1):
                if hasattr(place, name):
                    setattr(place, name, f)
    for module in (axes_divider, axes_grid, axes_rgb, axes_size, angle_helper, floating_axes, grid_finder, grid_helper_curvelinear):
        for cls in list(vars(module).values()):
            if not inspect.isclass(cls) or cls.__module__ != module.__name__ or issubclass(cls, artist_class()) or cls.__name__.startswith("_"):
                continue
            if "__init__" in vars(cls) or cls.__init__ is object.__init__:
                cls.__init__ = recorded_constructor(cls)
            for name, f in list(vars(cls).items()):
                if inspect.isfunction(f) and not name.startswith("_") and name.startswith(("append_", "set_", "add_", "new_", "toggle_", "update_grid")):
                    setattr(cls, name, recorded(f, True))
    for cls in vars(anchored_artists).values():
        if inspect.isclass(cls) and cls.__module__ == anchored_artists.__name__ and "__init__" in vars(cls):
            cls.__init__ = recorded_constructor(cls)
    # (bases of Axes classes that are no artists themselves)
    for cls in (parasite_axes.HostAxesBase, parasite_axes.ParasiteAxesBase, floating_axes.FloatingAxesBase):
        for name, f in list(vars(cls).items()):
            if inspect.isfunction(f) and not name.startswith("_") and name not in ("draw", "get_tightbbox", "pick"):
                setattr(cls, name, recorded(f, True))
    axisartist.Axes.__init__ = recorded_toolkit_axes(axisartist.Axes.__init__)
    kept_items = mpl_axes.Axes.AxisDict.__setitem__

    def __setitem__(self, key, value):
        return kept_items(self, key, value)
    mpl_axes.Axes.AxisDict.__setitem__ = recorded(__setitem__, True)


def recorded_toolkit_axes(func):
    """axisartist.Axes(fig, 1, 1, 1): recorded as fig.add_subplot(1, 1, 1, axes_class=axisartist.Axes); the add_subplot(ax) that follows, not."""
    @functools.wraps(func)
    def wrapper(self, *args, **kwargs):
        rec = ACTIVE
        if rec is None or getattr(_depth, "n", 0) or type(self) not in axes_classes():
            return func(self, *args, **kwargs)
        _depth.n = 1
        try:
            place = args[1:]
            method = "add_axes" if len(place) == 1 and isinstance(place[0], (list, tuple)) else "add_subplot"
            call = rec.before(method, args[0], place, {"axes_class": type(self), **kwargs})
            func(self, *args, **kwargs)
            rec.after(call, self, args[0])
        finally:
            _depth.n = 0
    return wrapper


def artist_class():
    from matplotlib.artist import Artist
    return Artist


def install_recorder():
    import inspect
    import matplotlib.pyplot as plt
    from matplotlib import artist, axis, collections as mcoll, colorizer, contour, figure, image, legend, lines, offsetbox, patches, patheffects, \
        spines, text, ticker
    from matplotlib.axes import Axes
    from matplotlib.colorbar import Colorbar
    from mpl_toolkits.mplot3d import art3d
    install_toolkits()
    for name in ("pathpatch_2d_to_3d", "patch_2d_to_3d", "line_2d_to_3d", "text_2d_to_3d", "line_collection_2d_to_3d", "poly_collection_2d_to_3d",
                 "patch_collection_2d_to_3d"):
        setattr(art3d, name, recorded_module_function(getattr(art3d, name), "art3d"))
    for name, f in list(vars(plt).items()):
        if not name.startswith("_") and inspect.isfunction(f) and f.__module__ == "matplotlib.pyplot" \
                and name not in ("show", "savefig", "close", "switch_backend", "isinteractive", "ion", "ioff",
                                 "getp", "rc_context"):  # (rc_context: what it changes is noted)
            setattr(plt, name, recorded(f, False))
    classes = set()
    # (set_clim, set_cmap, autoscale... of images and collections, and clabel of contour sets, are a mixin's, which is no Artist)
    pending = [Colorbar, artist.Artist, axis.Axis, figure.FigureBase, Axes, colorizer._ColorizerInterface, contour.ContourLabeler]
    while pending:
        cls = pending.pop()
        if cls in classes:
            continue
        classes.add(cls)
        pending.extend(cls.__subclasses__())
    for cls in classes:
        for name, f in list(vars(cls).items()):
            if type(f) is property and f.fset is not None and not name.startswith("_"):
                setattr(cls, name, recorded_assignment(name, f))
            if name.startswith("_") or not inspect.isfunction(f) or getattr(f, "_calculate_plot_recorded", False):
                continue
            if name in ("savefig", "draw", "draw_artist", "get_window_extent", "get_tightbbox", "stale_callback"):
                continue
            setattr(cls, name, recorded(f, True, name if name in ("get_axes", "text2D") else None))
    for cls in [*vars(patches).values(), *vars(mcoll).values(), art3d.Line3DCollection, art3d.Poly3DCollection]:
        if inspect.isclass(cls) and issubclass(cls, (patches.Patch, mcoll.Collection)) and "__init__" in vars(cls):
            cls.__init__ = recorded_constructor(cls)
    for cls in list(vars(offsetbox).values()):
        if inspect.isclass(cls) and issubclass(cls, (offsetbox.OffsetBox, offsetbox.AnnotationBbox)) and "__init__" in vars(cls):
            cls.__init__ = recorded_constructor(cls)
    for cls in list(vars(patheffects).values()):
        if inspect.isclass(cls) and issubclass(cls, patheffects.AbstractPathEffect):
            cls.__init__ = recorded_constructor(cls)
    for cls in list(vars(ticker).values()):
        if not (inspect.isclass(cls) and issubclass(cls, ticker.TickHelper)):
            continue
        for name, f in list(vars(cls).items()):
            if type(f) is property and f.fset is not None and not name.startswith("_"):
                setattr(cls, name, recorded_assignment(name, f))
            if name.startswith("set_") and name not in ("set_axis", "set_locs") or name == "use_overline":
                setattr(cls, name, recorded(f, True))
        if "__init__" in vars(cls) or cls in (ticker.NullFormatter, ticker.NullLocator):
            cls.__init__ = recorded_constructor(cls)
    Colorbar.__init__ = recorded_constructor(Colorbar)
    lines.Line2D.__init__ = recorded_constructor(lines.Line2D)
    text.Text.__init__ = recorded_constructor(text.Text)
    colorizer._ScalarMappable.__init__ = recorded_constructor(colorizer._ScalarMappable)
    from matplotlib.backends.backend_agg import FigureCanvasAgg
    FigureCanvasAgg.draw = recorded_drawing(FigureCanvasAgg.draw)
    from matplotlib import layout_engine
    for cls in (layout_engine.ConstrainedLayoutEngine, layout_engine.TightLayoutEngine):
        cls.set = recorded_layout(cls.set)
    del image, legend, lines, patches, spines, text  # imported so that their classes are listed


class Plugin:
    """The pytest plugin: keeps the PNG image_comparison tests, records them, writes the cases."""

    def __init__(self, out, baselines):
        self.out = out
        self.baselines = baselines
        self.results = {}
        self.cases = set()

    def pytest_configure(self, config):
        from matplotlib.testing import decorators
        install_recorder()
        work = self.out
        baselines = self.baselines

        def image_directories(func):
            module = pathlib.Path(sys.modules[func.__module__].__file__).stem
            result = work / "results" / module
            result.mkdir(parents=True, exist_ok=True)
            return baselines / module, result
        decorators._image_directories = image_directories
        original = decorators._ImageComparisonBase.compare
        plugin = self

        def compare(img, fig, baseline, extension, *, _lock=False):
            global ACTIVE
            rec, ACTIVE = ACTIVE, None
            node = plugin.current
            if plugin.figures is None:  # before the first of the test's figures is closed
                import matplotlib.pyplot as plt
                plugin.figures = len(set(plt.get_fignums()) - plugin.before)
            entry = {"test": node, "baseline": f"{pathlib.Path(img.baseline_dir).name}/{baseline}.{extension}"}
            entry["test"] = f"{pathlib.Path(img.baseline_dir).name}::{node.split('::')[-1]}"
            entry["actual"] = str((pathlib.Path(img.result_dir) / baseline).with_suffix(f".{extension}").relative_to(plugin.out))
            entry["tol"] = img.tol
            plugin.results.setdefault(node, []).append(entry)
            try:
                if rec is None:
                    entry["status"] = "not recorded"
                    entry["why"] = "no recorder"
                elif rec.problem:
                    entry["status"] = "not recorded"
                    entry["why"] = rec.problem
                else:
                    if img.remove_text:
                        entry["remove_text"] = True
                    if plugin.placeholders:
                        entry["real text"] = True
                    try:
                        if any(a.get_figure() is None for a in [*fig.artists, *fig.patches, *fig.lines, *fig.images, *fig.texts]):
                            raise NotRecorded("an artist put in a list of the figure by hand")  # (no call says so)
                        from matplotlib.backends.backend_agg import RendererAgg
                        if "draw_text" not in vars(RendererAgg):
                            raise NotRecorded("a renderer the test has changed")
                        without_text = remove_text_calls(rec, fig) if img.remove_text else []
                        model = rec.figure_file(img.savefig_kwargs, fig if plugin.figures > 1 else None, without_text)
                        model["calls"].extend(without_text)
                    except NotRecorded as e:
                        entry["status"] = "not recorded"
                        entry["why"] = str(e)
                    else:
                        case = plugin.out / "cases" / pathlib.Path(img.baseline_dir).name / baseline
                        if case in plugin.cases:  # (several tests may share a baseline)
                            case = case.with_name(f"{case.name}--{re.sub('[^A-Za-z0-9_]+', '-', node.split('::')[-1])}")
                        plugin.cases.add(case)
                        case.mkdir(parents=True, exist_ok=True)
                        (case / "fig.json").write_text(json.dumps(model, ensure_ascii=False) + "\n")
                        entry["status"] = "recorded"
                        entry["case"] = str(case.relative_to(plugin.out))
                try:
                    original(img, fig, baseline, extension, _lock=_lock)
                    entry["matplotlib"] = "equal"
                except Exception as e:  # noqa: BLE001: matplotlib's own result against its baseline
                    entry["matplotlib"] = f"{type(e).__name__}: {str(e).splitlines()[0][:200]}"
                drawn = plugin.out / entry["actual"]
                if entry["status"] == "recorded" and drawn.exists():  # (the next test of this baseline draws over it)
                    entry["actual"] = f"{entry['case']}/actual.{extension}"
                    shutil.copyfile(drawn, plugin.out / entry["actual"])
            finally:
                ACTIVE = rec
        decorators._ImageComparisonBase.compare = compare

    def pytest_collection_modifyitems(self, config, items):
        keep = []
        for item in items:
            function = getattr(item, "function", None)
            spec = getattr(item, "callspec", None)
            if function is None or spec is None or spec.params.get("extension") != "png":
                continue
            if not is_image_comparison(function):
                continue
            keep.append(item)
        items[:] = keep

    @pytest.hookimpl(hookwrapper=True)
    def pytest_runtest_call(self, item):
        global ACTIVE
        import matplotlib.pyplot as plt
        self.current = item.nodeid
        self.figures = None
        self.placeholders = "text_placeholders" in getattr(item, "fixturenames", ())
        self.before = set(plt.get_fignums())
        if self.placeholders:  # (its patches undone: the texts are drawn)
            item._request.getfixturevalue("monkeypatch").undo()
        ACTIVE = Recorder()
        try:
            yield
        finally:
            ACTIVE = None

    def pytest_runtest_logreport(self, report):
        if report.when == "call" and report.outcome != "passed":
            for entry in self.results.get(report.nodeid, []):
                entry.setdefault("pytest", report.outcome)
            if report.nodeid not in self.results:
                self.results[report.nodeid] = [{"test": report.nodeid, "status": "not recorded",
                                                "why": "the test did not reach the comparison (" + report.outcome + ")"}]


def is_image_comparison(function, seen=None):
    """Whether image_comparison's wrapper is among the functions this one closes over."""
    seen = set() if seen is None else seen
    if id(function) in seen or not callable(function):
        return False
    seen.add(id(function))
    code = getattr(function, "__code__", None)
    if code is not None and "baseline_images" in code.co_freevars:
        return True
    for cell in getattr(function, "__closure__", None) or ():
        try:
            inner = cell.cell_contents
        except ValueError:
            continue
        if callable(inner) and is_image_comparison(inner, seen):
            return True
        if hasattr(inner, "__dict__") and is_image_comparison(getattr(inner, "func", None), seen):
            return True
    return False


def remove_text_calls(rec, fig):
    """remove_ticks_and_titles, as calls on the figure's axes (all must be named)."""
    fig_name = rec.name_of(fig)
    if fig_name is None:
        raise NotRecorded("remove_text on a figure no recorded call made")
    rec.use(fig_name)
    calls = [{"on": fig_name, "call": "suptitle", "args": [""]}]
    for ax in fig.get_axes():
        name = rec.name_of(ax)
        if name is None:
            raise NotRecorded("remove_text on axes no recorded call made")
        if ax.child_axes:
            raise NotRecorded("remove_text on child axes")
        rec.use(name)
        calls.append({"on": name, "call": "set_title", "args": [""]})
        for which in ("xaxis", "yaxis", *(("zaxis",) if ax.name == "3d" else ())):
            for major in ("major", "minor"):
                calls.append({"on": f"{name}.{which}", "call": f"set_{major}_formatter", "args": [{"$new": "NullFormatter"}]})
    return calls


def tests_of(module):
    """The directory of a test module: matplotlib's, or a toolkit's."""
    import matplotlib
    tests = pathlib.Path(matplotlib.__file__).parent / "tests"
    toolkits = [tests.parents[1] / "mpl_toolkits" / name / "tests" for name in ("mplot3d", "axes_grid1", "axisartist")]
    return next(d for d in (tests, *toolkits) if (d / f"{module}.py").exists())


def phase1(module, out, baselines):
    import pytest
    tests = tests_of(module)
    plugin = Plugin(out, baselines)
    pytest.main([str(tests / f"{module}.py"), "-q", "-p", "no:cacheprovider", "-W", "ignore",
                 "--rootdir", str(out), "-o", "addopts="], plugins=[plugin])
    results = [e for entries in plugin.results.values() for e in entries]
    (out / "phase1").mkdir(parents=True, exist_ok=True)
    (out / "phase1" / f"{module}.json").write_text(json.dumps(results, indent=1) + "\n")


# ---------------------------------------------------------------------------------------------------
# Phase 2: draw and compare

RUNNER = r"""
import runpy, sys
import matplotlib
matplotlib.use("agg")
import matplotlib.pyplot as plt
runpy.run_path(sys.argv[1], run_name="calculate_plot_conformance")
plt.gcf().savefig(sys.argv[2])
"""


def limit():
    resource.setrlimit(resource.RLIMIT_AS, (MEMORY, MEMORY))


def same(expected, actual):
    """compare_images at tolerance 0: "equal", "differs", or why the sizes differ."""
    from matplotlib.testing.compare import compare_images
    from matplotlib.testing.exceptions import ImageComparisonFailure
    try:
        return "equal" if compare_images(str(expected), str(actual), 0) is None else "differs"
    except ImageComparisonFailure as e:
        return "differs: " + str(e)[:200]
    except Exception as e:  # noqa: BLE001: an empty or unreadable image
        return "fails: " + str(e)[:200]


def draw(entry, cplot, baselines):
    """cplot's drawing and the exported script's, against matplotlib's own drawing of the test (the
    identity asked for) and against the baseline (which matplotlib may meet only within the test's
    tolerance)."""
    case = WORK / entry["case"]
    baseline = baselines / entry["baseline"]
    script = case / "fig.py"
    r = subprocess.run([cplot, "export-py", str(case / "fig.json"), str(script)], capture_output=True, text=True)
    if r.returncode:
        entry["cplot"] = "refused: " + (r.stderr.strip() or r.stdout.strip())
        return entry
    ours = case / "cplot.png"
    r = subprocess.run([cplot, "draw", str(case / "fig.json"), str(ours), "--fonts", str(ROOT / "fonts" / "ttf")],
                       capture_output=True, text=True, timeout=600)
    entry["cplot"] = "drawn" if r.returncode == 0 else "refused: " + (r.stderr.strip() or r.stdout.strip())[:300]
    theirs = case / "script.png"
    r = subprocess.run([sys.executable, "-I", "-c", RUNNER, str(script), str(theirs)], capture_output=True, text=True,
                       preexec_fn=limit, timeout=600, cwd=case)
    actual = WORK / entry["actual"]
    if r.returncode:
        entry["script"] = "fails: " + r.stderr.strip().splitlines()[-1][:300] if r.stderr.strip() else "fails"
    else:
        entry["script"] = same(actual, theirs)
    if entry["cplot"] == "drawn":
        entry["cplot"] = same(actual, ours)
        entry["cplot baseline"] = same(baseline, ours)
    return entry


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("cplot")
    parser.add_argument("modules", nargs="*")
    parser.add_argument("--baselines", type=pathlib.Path, required=True,
                        help="lib/matplotlib/tests/baseline_images of matplotlib 3.11.2's source distribution")
    parser.add_argument("--phase1-module")
    parser.add_argument("--jobs", type=int, default=8)
    parser.add_argument("--phase2-only", action="store_true", help="draw what an earlier run recorded")
    a = parser.parse_args()
    if os.environ.get("MPL_IGNORE_SYSTEM_FONTS") != "1":
        sys.exit("set MPL_IGNORE_SYSTEM_FONTS=1")
    os.environ["LC_ALL"] = "C.UTF-8"  # (text is shaped for the locale's language: the exported scripts' is this one)
    if a.phase1_module:
        limit()
        phase1(a.phase1_module, WORK, a.baselines)
        return
    import matplotlib
    assert matplotlib.__version__ == "3.11.2", matplotlib.__version__
    tests = tests_of(a.modules[0] if a.modules else "test_axes")
    link = tests / "baseline_images"  # matplotlib.tests refuses to load without its test data
    if link.is_symlink() and not link.exists():
        link.unlink()  # (made for a source distribution that has moved)
    if not link.exists():
        link.symlink_to(a.baselines.resolve(), target_is_directory=True)
    modules = a.modules or sorted(p.stem for p in tests.glob("test_*.py")
                                  if "image_comparison" in p.read_text(encoding="utf-8"))
    WORK.mkdir(parents=True, exist_ok=True)
    cplot = str(WORK / "cplot")  # a copy: a rebuild during the run does not take it away
    shutil.copy2(a.cplot, cplot)

    def run1(module):
        r = subprocess.run([sys.executable, "-I", __file__, cplot, "--phase1-module", module,
                            "--baselines", str(a.baselines)], capture_output=True, text=True, timeout=3600)
        out = WORK / "phase1" / f"{module}.json"
        if not out.exists():
            return [{"test": module, "status": "not recorded", "why": "pytest did not finish: " +
                     (r.stderr.strip().splitlines() or ["?"])[-1][:200]}]
        return json.loads(out.read_text())

    if a.phase2_only:
        entries = [e for m in modules if (WORK / "phase1" / f"{m}.json").exists()
                   for e in json.loads((WORK / "phase1" / f"{m}.json").read_text())]
    else:
        with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
            entries = [e for result in pool.map(run1, modules) for e in result]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        drawn = list(pool.map(lambda e: draw(e, cplot, a.baselines) if e.get("status") == "recorded" else e, entries))
    (WORK / "results.json").write_text(json.dumps(drawn, indent=1) + "\n")
    summarise(drawn)


def summarise(entries):
    total = len(entries)
    count = collections.Counter()
    why = collections.Counter()
    refusals = collections.Counter()
    for e in entries:
        if e.get("status") != "recorded":
            count["not recorded"] += 1
            why[e.get("why", "?").split(":")[0][:80]] += 1
            continue
        count["recorded"] += 1
        count["script " + e.get("script", "?").split(":")[0]] += 1
        c = e.get("cplot", "?")
        count["cplot " + c.split(":")[0]] += 1
        if c.startswith("refused"):
            reason = c[len("refused: "):]
            if reason.startswith("cplot: ") and ": " in reason[len("cplot: "):]:
                reason = reason[len("cplot: "):].split(": ", 1)[1]  # without the file's name
            refusals[reason[:100]] += 1
    print(f"{total} PNG baselines of image_comparison tests")
    for k, n in sorted(count.items()):
        print(f"  {k}: {n}")
    equal = sum(1 for e in entries if e.get("cplot") == "equal")
    print(f"conformance: {equal} of {total} test images drawn identically to matplotlib's "
          f"({100 * equal / max(total, 1):.1f} %)")
    baseline = sum(1 for e in entries if e.get("cplot baseline") == "equal")
    print(f"  of them identical to the baseline image too: {baseline}")
    modules = collections.defaultdict(collections.Counter)
    for e in entries:
        m = e.get("baseline", e["test"]).split("/")[0].split("::")[0]
        modules[m]["all"] += 1
        modules[m]["equal"] += e.get("cplot") == "equal"
    print("by module (equal of all):")
    for m, c in sorted(modules.items(), key=lambda kv: -kv[1]["all"]):
        print(f"  {m}: {c['equal']} of {c['all']}")
    print("why not recorded (top 25):")
    for k, n in why.most_common(25):
        print(f"  {n:5d}  {k}")
    print("why cplot refuses (top 25):")
    for k, n in refusals.most_common(25):
        print(f"  {n:5d}  {k}")


if __name__ == "__main__":
    main()
