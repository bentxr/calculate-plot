# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

a = np.array([0, 12, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10], dtype=np.int64)
a_missing = np.isin(np.arange(51), [0])
b = np.array([3.0, np.nan, 0.5, 3.5, 1.5, 4.5, 2.5, 0.5, 3.5, 1.5, 5.5, 2.5, 0.5, 3.5, 1.5, 5.5, 2.5, 0.5, 4.5, 1.5, 5.5, 2.5, 0.5, 4.5, 1.5, 5.5, 3.5, 0.5, 4.5, 1.5, 5.5, 3.5, 0.5, 4.5, 2.5, 5.5, 3.5, 0.5, 4.5, 2.5, 5.5, 3.5, 1.5, 4.5, 2.5, 5.5, 3.5, 1.5, 4.5, 2.5, 0.5], dtype=float)
on_grid = np.isfinite(np.where(a_missing, np.nan, a)) & np.isfinite(b)
a_grid = np.unique(np.where(a_missing, np.nan, a)[on_grid])
b_grid = np.unique(b[on_grid])
v = np.array([1.0, 1.0, 9.25, 22.25, 3.25, 48.25, np.nan, 4.25, 27.25, 2.25, 59.25, 12.25, 1.25, 34.25, 3.25, 54.25, 17.25, 0.25, 41.25, 6.25, 51.25, 24.25, 1.25, 36.25, 11.25, 50.25, 27.25, 4.25, 33.25, 18.25, 51.25, 22.25, 9.25, 32.25, 17.25, 54.25, 19.25, 16.25, 33.25, 12.25, 59.25, 18.25, 11.25, 36.25, 9.25, 66.25, 19.25, 6.25, 41.25, 8.25, 8.0], dtype=float)
v_grid = np.full((b_grid.size, a_grid.size), np.nan)
v_grid[np.searchsorted(b_grid, b[on_grid]), np.searchsorted(a_grid, np.where(a_missing, np.nan, a)[on_grid])] = v[on_grid]
n = np.array([1, 1, 0, 29, 10, 39, 20, 1, 30, 11, 40, 21, 2, 31, 12, 41, 22, 3, 32, 13, 42, 23, 4, 33, 14, 43, 24, 5, 34, 15, 44, 25, 6, 35, 16, 45, 26, 7, 36, 17, 46, 27, 8, 37, 18, 47, 28, 9, 38, 19, 0], dtype=np.int64)
cells_on_grid = np.isfinite(np.where(a_missing, np.nan, a)) & np.isfinite(b) & (n < 32)
cells_a_grid = np.unique(np.where(a_missing, np.nan, a)[cells_on_grid])
cells_b_grid = np.unique(b[cells_on_grid])
n_grid = np.full((cells_b_grid.size, cells_a_grid.size), np.nan)
n_grid[np.searchsorted(cells_b_grid, b[cells_on_grid]), np.searchsorted(cells_a_grid, np.where(a_missing, np.nan, a)[cells_on_grid])] = n[cells_on_grid]
hot = np.array([True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, False, True, True, True], dtype=np.bool)
hot_grid = np.full((b_grid.size, a_grid.size), np.nan)
hot_grid[np.searchsorted(b_grid, b[on_grid]), np.searchsorted(a_grid, np.where(a_missing, np.nan, a)[on_grid])] = hot[on_grid]

fig, ax = plt.subplots()
ax.pcolormesh(a_grid, b_grid, v_grid)
ax.contour(cells_a_grid, cells_b_grid, n_grid, colors='white')
ax.imshow(hot_grid, extent=[30, 45, 0, 6], origin='lower')
ax.set_xlim(8, 46)

if __name__ == "__main__":
    plt.show()
