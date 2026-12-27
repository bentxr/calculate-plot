# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import anchored_artists

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax = fig.add_subplot()
ax.imshow([[0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3], [3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6], [6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9], [9, 1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12], [12, 4, 9, 1, 6, 11, 3, 8, 0, 5, 10, 2], [2, 7, 12, 4, 9, 1, 6, 11, 3, 8, 0, 5], [5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3, 8], [8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11], [11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1], [1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4]])
a = anchored_artists.AnchoredSizeBar(ax.transData, 2, '2 units', 'lower center', pad=0.1, borderpad=0.5, sep=5, frameon=False, color='white')
ax.add_artist(a)
b = anchored_artists.AnchoredSizeBar(ax.transData, 3, '$3\\mu$m', loc=1, size_vertical=0.4, label_top=True, fontproperties={'size': 14, 'family': 'serif'})
ax.add_artist(b)
c = anchored_artists.AnchoredSizeBar(ax.transData, 1.5, '', loc='upper left', size_vertical=0.3, fill_bar=False, color='r', prop={'size': 8})
ax.add_artist(c)

if __name__ == "__main__":
    plt.show()
