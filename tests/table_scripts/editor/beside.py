# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import csv
import locale
import pathlib

import matplotlib.pyplot as plt
from matplotlib import patheffects
import matplotlib.patches as mpatches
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


stars = read_table('stars.csv')
ra = np.array(stars['ra'], dtype=float)
n = np.array([value or '0' for value in stars['n']], dtype=np.int64)
n_missing = np.array([value == '' for value in stars['n']], dtype=np.bool)
size = np.array([value or 'nan' for value in stars['size']], dtype=float)
large = size > 20
other = read_table('other.csv')
x = np.array(other['x'], dtype=np.int64)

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
