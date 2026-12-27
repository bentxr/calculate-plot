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
a = anchored_artists.AnchoredDirectionArrows(ax.transAxes, 'X', 'Y')
ax.add_artist(a)

if __name__ == "__main__":
    plt.show()
