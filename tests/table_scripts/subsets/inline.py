# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib.path import Path
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

ra = np.array([1.5, 2.5, 3.5, 4.5, 5.5, 6.5], dtype=float)
flux = np.array([10.0, 100.0, np.nan, 1000.0, np.nan, 40.0], dtype=float)
bright = flux > 50
index = np.arange(6)
n = np.array([1, 2, 0, 4, 5, 3], dtype=np.int64)
flux_missing = np.isin(np.arange(6), [2])
faint = ((~(bright)) & ((1 < ra) & (ra < 7))) & ~flux_missing
kind = np.array(['star', 'galaxy', 'star', '', 'star', 'quasar'], dtype=np.str_)
kind_missing = np.isin(np.arange(6), [3])
n_missing = np.isin(np.arange(6), [2])
inside = Path([(0, 0), (7, 0), (7, 4.5), (0, 4.5)]).contains_points(np.column_stack((ra, n))) & ~n_missing
picked = np.isin(np.arange(6), [1, 4, 5])

fig, ax = plt.subplots()
ax.scatter(ra[bright], np.log10(flux)[bright], c=(index * 2.0)[bright], s=(n * 30)[bright])
ax.scatter(ra[faint], np.full(6, 0.5)[faint], marker='x')
ax.scatter(ra[((kind == 'star') | (n > 4)) & ~(kind_missing | n_missing)], np.where(n_missing, np.nan, n / 2)[((kind == 'star') | (n > 4)) & ~(kind_missing | n_missing)], marker='+')
ax.plot(ra[inside], n[inside])
ax.plot(ra[picked], ra[picked])

if __name__ == "__main__":
    plt.show()
