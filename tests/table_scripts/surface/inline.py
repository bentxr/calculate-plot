# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

a = np.array([0, 12, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16, 10, 20, 14, 24, 18, 12, 22, 16], dtype=np.int64)
a_missing = np.isin(np.arange(50), [0])
b = np.array([3.0, np.nan, 0.5, 3.5, 1.5, 4.5, 2.5, 0.5, 3.5, 1.5, 5.5, 2.5, 0.5, 3.5, 1.5, 5.5, 2.5, 0.5, 4.5, 1.5, 5.5, 2.5, 0.5, 4.5, 1.5, 5.5, 3.5, 0.5, 4.5, 1.5, 5.5, 3.5, 0.5, 4.5, 2.5, 5.5, 3.5, 0.5, 4.5, 2.5, 5.5, 3.5, 1.5, 4.5, 2.5, 5.5, 3.5, 1.5, 4.5, 2.5], dtype=float)
on_grid = np.isfinite(np.where(a_missing, np.nan, a)) & np.isfinite(b)
a_grid = np.unique(np.where(a_missing, np.nan, a)[on_grid])
b_grid = np.unique(b[on_grid])
n = np.array([1, 1, 0, 29, 10, 39, 20, 1, 30, 11, 40, 21, 2, 31, 12, 41, 22, 3, 32, 13, 42, 23, 4, 33, 14, 43, 24, 5, 34, 15, 44, 25, 6, 35, 16, 45, 26, 7, 36, 17, 46, 27, 8, 37, 18, 47, 28, 9, 38, 19], dtype=np.int64)
n_grid = np.full((b_grid.size, a_grid.size), np.nan)
n_grid[np.searchsorted(b_grid, b[on_grid]), np.searchsorted(a_grid, np.where(a_missing, np.nan, a)[on_grid])] = n[on_grid]

fig, ax = plt.subplots(subplot_kw={'projection': '3d'})
ax.plot_surface(np.meshgrid(a_grid, b_grid)[0], np.meshgrid(a_grid, b_grid)[1], n_grid, cmap='viridis')

if __name__ == "__main__":
    plt.show()
