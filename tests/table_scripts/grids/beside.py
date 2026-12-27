# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import csv
import locale
import pathlib

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")


def read_table(file_name):
    """The columns of a CSV file beside this script, by their names, as lists of texts."""
    with open(pathlib.Path(__file__).with_name(file_name), encoding="utf-8", newline="") as file:
        names, *rows = csv.reader(file)
    return {name: [row[i] for row in rows] for i, name in enumerate(names)}


cells = read_table('cells.csv')
a = np.array([value or '0' for value in cells['a']], dtype=np.int64)
a_missing = np.array([value == '' for value in cells['a']], dtype=np.bool)
b = np.array([value or 'nan' for value in cells['b']], dtype=float)
on_grid = np.isfinite(np.where(a_missing, np.nan, a)) & np.isfinite(b)
a_grid = np.unique(np.where(a_missing, np.nan, a)[on_grid])
b_grid = np.unique(b[on_grid])
v = np.array([value or 'nan' for value in cells['v']], dtype=float)
v_grid = np.full((b_grid.size, a_grid.size), np.nan)
v_grid[np.searchsorted(b_grid, b[on_grid]), np.searchsorted(a_grid, np.where(a_missing, np.nan, a)[on_grid])] = v[on_grid]
n = np.array(cells['n'], dtype=np.int64)
cells_on_grid = np.isfinite(np.where(a_missing, np.nan, a)) & np.isfinite(b) & (n < 32)
cells_a_grid = np.unique(np.where(a_missing, np.nan, a)[cells_on_grid])
cells_b_grid = np.unique(b[cells_on_grid])
n_grid = np.full((cells_b_grid.size, cells_a_grid.size), np.nan)
n_grid[np.searchsorted(cells_b_grid, b[cells_on_grid]), np.searchsorted(cells_a_grid, np.where(a_missing, np.nan, a)[cells_on_grid])] = n[cells_on_grid]
hot = np.array([value == 'True' for value in cells['hot']], dtype=np.bool)
hot_grid = np.full((b_grid.size, a_grid.size), np.nan)
hot_grid[np.searchsorted(b_grid, b[on_grid]), np.searchsorted(a_grid, np.where(a_missing, np.nan, a)[on_grid])] = hot[on_grid]

fig, ax = plt.subplots()
ax.pcolormesh(a_grid, b_grid, v_grid)
ax.contour(cells_a_grid, cells_b_grid, n_grid, colors='white')
ax.imshow(hot_grid, extent=[30, 45, 0, 6], origin='lower')
ax.set_xlim(8, 46)

if __name__ == "__main__":
    plt.show()
