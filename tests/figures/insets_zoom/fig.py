# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import inset_locator

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax = fig.add_subplot()
ax.imshow([[0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3], [3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6], [6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9], [9, 1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12], [12, 4, 9, 1, 6, 11, 3, 8, 0, 5, 10, 2], [2, 7, 12, 4, 9, 1, 6, 11, 3, 8, 0, 5], [5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3, 8], [8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11], [11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1], [1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4]], extent=[-3, 4, -4, 3], origin='lower')
axins = inset_locator.zoomed_inset_axes(ax, 3, loc='upper right')
axins.imshow([[0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3], [3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6], [6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9], [9, 1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12], [12, 4, 9, 1, 6, 11, 3, 8, 0, 5, 10, 2], [2, 7, 12, 4, 9, 1, 6, 11, 3, 8, 0, 5], [5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3, 8], [8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11], [11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1], [1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4]], extent=[-3, 4, -4, 3], origin='lower')
axins.set_xlim(-1.5, -0.9)
axins.set_ylim(-2.5, -1.9)
inset_locator.mark_inset(ax, axins, 2, 4, fc='none', ec='0.5')

if __name__ == "__main__":
    plt.show()
