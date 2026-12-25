# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import csv
import locale
import pathlib

import matplotlib.pyplot as plt
from matplotlib.path import Path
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
flux = np.array([value or 'nan' for value in stars['flux']], dtype=float)
bright = flux > 50
index = np.arange(len(stars['ra']))
n = np.array([value or '0' for value in stars['n']], dtype=np.int64)
flux_missing = np.array([value == '' for value in stars['flux']], dtype=np.bool)
faint = ((~(bright)) & ((1 < ra) & (ra < 7))) & ~flux_missing
kind = np.array(stars['kind'], dtype=np.str_)
kind_missing = np.array([value == '' for value in stars['kind']], dtype=np.bool)
n_missing = np.array([value == '' for value in stars['n']], dtype=np.bool)
inside = Path([(0, 0), (7, 0), (7, 4.5), (0, 4.5)]).contains_points(np.column_stack((ra, n))) & ~n_missing
picked = np.isin(np.arange(len(stars['ra'])), [1, 4, 5])

fig, ax = plt.subplots()
ax.scatter(ra[bright], np.log10(flux)[bright], c=(index * 2.0)[bright], s=(n * 30)[bright])
ax.scatter(ra[faint], np.full(len(stars['ra']), 0.5)[faint], marker='x')
ax.scatter(ra[((kind == 'star') | (n > 4)) & ~(kind_missing | n_missing)], np.where(n_missing, np.nan, n / 2)[((kind == 'star') | (n > 4)) & ~(kind_missing | n_missing)], marker='+')
ax.plot(ra[inside], n[inside])
ax.plot(ra[picked], ra[picked])

if __name__ == "__main__":
    plt.show()
