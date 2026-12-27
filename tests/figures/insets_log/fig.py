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
ax.loglog([1, 10, 100], [3, 50, 900])
axins = inset_locator.zoomed_inset_axes(ax, 1.5, loc=2, bbox_to_anchor=[0.1, 0.5, 0.4, 0.4], bbox_transform=fig.transFigure)
axins.loglog([1, 10, 100], [3, 50, 900])
axins.set_xlim(5, 20)
axins.set_ylim(20, 90)
inset_locator.mark_inset(ax, axins, 1, 3, facecolor='y', fill=False)

if __name__ == "__main__":
    plt.show()
