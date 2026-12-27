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
a = inset_locator.inset_axes(ax, '100%', '100%', bbox_to_anchor=[0, 0.1, 0.35, 0.6], bbox_transform=ax.transAxes, loc=3, borderpad=1)
b = inset_locator.inset_axes(ax, '5%', '100%', loc='lower left', bbox_to_anchor=[1.05, 0, 1, 1], bbox_transform=ax.transAxes, borderpad=0)
im = ax.imshow([[0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3], [3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6], [6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9], [9, 1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12], [12, 4, 9, 1, 6, 11, 3, 8, 0, 5, 10, 2], [2, 7, 12, 4, 9, 1, 6, 11, 3, 8, 0, 5], [5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3, 8], [8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11], [11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1], [1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4]])
fig.colorbar(im, cax=b)

if __name__ == "__main__":
    plt.show()
