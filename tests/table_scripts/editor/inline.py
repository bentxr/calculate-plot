# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects
import matplotlib.patches as mpatches
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

ra = np.array([1.5, 2.5, 3.5, 4.5, 5.5, 6.5], dtype=float)
n = np.array([1, 2, 0, 4, 5, 3], dtype=np.int64)
n_missing = np.isin(np.arange(6), [2])
size = np.array([11.5, 22.5, np.nan, 44.5, 55.5, 36.5], dtype=float)
large = size > 20
x = np.array([1, 2, 2, 4], dtype=np.int64)

plt.rcParams.update({
    'axes.grid': True,
    'lines.linewidth': 2.5,
})
fig, axs = plt.subplots(1, 2, layout='constrained')
scatter1 = axs[0].scatter(ra, np.where(n_missing, np.nan, n), c=size, cmap='magma_r')
fig.colorbar(scatter1, ax=axs[0], label='size')
outline = patheffects.withStroke(linewidth=6, foreground='C1')
axs[0].plot(ra[large], (size / 10)[large], path_effects=[outline])
rectangle1 = mpatches.Rectangle([2, 1], 1.5, 2, fill=False)
axs[0].add_patch(rectangle1)
axs[1].hist(x)

if __name__ == "__main__":
    plt.show()
