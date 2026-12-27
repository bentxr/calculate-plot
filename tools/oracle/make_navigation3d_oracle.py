#!/usr/bin/env python3
"""Records what the mouse does on matplotlib's 3D axes: drags without a tool (the left button turns the box, in each of the
styles of rcParams["axes3d.mouserotationstyle"], with and without "control"; the middle one moves the data, the right one zooms),
with the pointer told of on its way, and the toolbar's pan and zoom; and the toolbar's text for some places. The canvas and its events
are those of make_navigation_oracle.py. Writes tests/oracle/navigation3d.json: for each gesture, the angles and the limits of
its Axes after it (float.hex) and the SHA-256 of the RGBA buffer drawn after it.

  LC_ALL=C.UTF-8 MPL_IGNORE_SYSTEM_FONTS=1 tools/oracle/.venv/bin/python -I tools/oracle/make_navigation3d_oracle.py
"""
import hashlib
import json
import pathlib
import sys

HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
import make_figures  # noqa: E402
from make_navigation_oracle import event  # noqa: E402
import matplotlib as mpl  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib.backend_bases import MouseButton, NavigationToolbar2  # noqa: E402

CASES = ["three_views", "three_scatter", "three_aspects", "three_subplots", "three_ticks", "three_rc"]
CANVASES = [(640, 480, 1.0), (500, 420, 2.0)]
STYLES = ["azel", "trackball", "sphere", "arcball"]


def setup(case, width, height, ratio):
    """As make_navigation_oracle.setup, without a layout engine: one would move the Axes under the pointer at each drawing."""
    fig = make_figures.run_script(make_figures.FIGURES / case / "fig.py")
    fig.set_layout_engine("none")
    fig.canvas._set_device_pixel_ratio(ratio)
    fig.set_size_inches(width * ratio / fig.dpi, height * ratio / fig.dpi, forward=False)
    fig.canvas.draw()
    return fig, fig.canvas, NavigationToolbar2(fig.canvas)


def state(fig, k):
    fig.canvas.draw()
    ax = fig.get_axes()[k]
    rgba = np.ascontiguousarray(np.asarray(fig.canvas.buffer_rgba()))
    return {"view": [float(v).hex() for v in (ax.elev, ax.azim, ax.roll, *ax.get_xlim(), *ax.get_ylim(), *ax.get_zlim())],
            "sha256": hashlib.sha256(rgba.tobytes()).hexdigest()}


def gestures(fig, height, ratio, canvas_index):
    out = []
    for k, ax in enumerate(fig.get_axes()):
        if ax.name != "3d":
            continue
        x0, y0, x1, y1 = ax.bbox.extents
        w, h = (x1 - x0) / ratio, (y1 - y0) / ratio
        left, top = x0 / ratio, height - y1 / ratio

        def at(u, v):
            return (round(left + u * w, 2), round(top + v * h, 2))
        style = STYLES[(k + canvas_index) % 4]
        way = [at(0.52, 0.5), at(0.6, 0.42), at(0.7, 0.45)]
        free = {"axes": k, "tool": "free", "key": None}
        out += [
            {**free, "button": 1, "style": style, "from": at(0.5, 0.5), "between": way, "to": at(0.75, 0.3)},
            {**free, "button": 1, "style": STYLES[(k + canvas_index + 1) % 4], "from": at(0.2, 0.3), "between": [], "to": at(0.35, 0.8)},
            {**free, "button": 1, "style": STYLES[(k + canvas_index + 2) % 4], "key": "control", "from": at(0.4, 0.6), "between": way, "to": at(0.8, 0.8)},
            {**free, "button": 1, "style": STYLES[(k + canvas_index + 3) % 4], "from": at(0.02, 0.03), "between": [at(0.05, 0.4), at(-3, 0.5)], "to": at(0.97, 0.95)},
            {**free, "button": 1, "style": style, "from": at(0.5, 0.5), "between": [], "to": at(0.5, 0.5)},
            {**free, "button": 2, "style": style, "from": at(0.5, 0.5), "between": way, "to": at(0.75, 0.3)},
            {**free, "button": 3, "style": style, "from": at(0.5, 0.5), "between": way[:1], "to": at(0.55, 0.3)},
            {**free, "button": 3, "style": style, "from": at(0.5, 0.2), "between": [], "to": at(0.55, 0.6)},
        ]
        pan = {"axes": k, "tool": "pan", "style": style, "from": at(0.5, 0.5), "between": way, "to": at(0.65, 0.7)}
        out += [{**pan, "button": 1, "key": None}, {**pan, "button": 3, "key": "x", "between": []}, {**pan, "button": 1, "key": "y"}]
        zoom = {"axes": k, "tool": "zoom", "style": style, "between": []}
        out += [{**zoom, "button": 1, "key": None, "from": at(0.3, 0.3), "to": at(0.6, 0.75)},
                {**zoom, "button": 3, "key": None, "from": at(0.8, 0.7), "to": at(0.4, 0.3)},
                {**zoom, "button": 1, "key": "x", "from": at(0.3, 0.5), "to": at(0.6, 0.51)},
                {**zoom, "button": 3, "key": "y", "from": at(0.5, 0.3), "to": at(0.51, 0.7)}]
    return out


def run(case, width, height, ratio, g):
    fig, canvas, toolbar = setup(case, width, height, ratio)
    mpl.rcParams["axes3d.mouserotationstyle"] = g["style"]
    button = MouseButton(g["button"])
    way = [*g["between"], g["to"]]
    before = state(fig, g["axes"])
    press = event(canvas, "button_press_event", g["from"], button, g["key"])
    if g["tool"] == "free":
        ax = fig.get_axes()[g["axes"]]
        ax._button_press(press)
        for to in way:
            ax._on_move(event(canvas, "motion_notify_event", to, None, g["key"], buttons={button}))
            canvas.draw()
        ax.button_pressed = None
    elif g["tool"] == "pan":
        toolbar.pan()
        toolbar.press_pan(press)
        for to in way:
            toolbar.drag_pan(event(canvas, "motion_notify_event", to, None, g["key"], buttons={button}))
            canvas.draw()
        toolbar.release_pan(event(canvas, "button_release_event", g["to"], button, g["key"]))
    else:
        toolbar.zoom()
        toolbar.press_zoom(press)
        toolbar.release_zoom(event(canvas, "button_release_event", g["to"], button, g["key"]))
    after = state(fig, g["axes"])
    return None if after == before else after


def texts(case, width, height, ratio):
    fig, canvas, toolbar = setup(case, width, height, ratio)
    out = []
    for ax in fig.get_axes():
        x0, y0, x1, y1 = ax.bbox.extents
        for u, v in ((0.5, 0.5), (0.31, 0.42), (0.77, 0.6), (0.05, 0.9)):
            at = (round((x0 + u * (x1 - x0)) / ratio, 2), round(height - (y0 + v * (y1 - y0)) / ratio, 2))
            out.append([*at, toolbar._mouse_event_to_message(event(canvas, "motion_notify_event", at, None, None))])
    return out


def main():
    out = {"_note": "matplotlib 3.11.2 Axes3D and NavigationToolbar2 on an emulated Qt canvas (tools/oracle/make_navigation3d_oracle.py)",
           "cases": [], "texts": []}
    for case in CASES:
        for index, (width, height, ratio) in enumerate(CANVASES):
            fig, _, _ = setup(case, width, height, ratio)
            for g in gestures(fig, height, ratio, index):
                result = run(case, width, height, ratio, g)
                out["cases"].append({"case": case, "width": width, "height": height, "ratio": ratio, **g, **({"ignored": True} if result is None else result)})
            out["texts"].append({"case": case, "width": width, "height": height, "ratio": ratio, "at": texts(case, width, height, ratio)})
    path = HERE.parents[1] / "tests" / "oracle" / "navigation3d.json"
    path.write_text(json.dumps(out, indent=0) + "\n")
    print(f"{len(out['cases'])} gestures, {sum('ignored' in c for c in out['cases'])} ignored -> {path}")


if __name__ == "__main__":
    main()
