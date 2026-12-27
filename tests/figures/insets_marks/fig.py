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
ax.plot([0, 1, 2, 3], [0, 4, 1, 2])
axins = inset_locator.zoomed_inset_axes(ax, 2.5, loc=4, borderpad=2)
axins.plot([0, 1, 2, 3], [0, 4, 1, 2])
axins.set_xlim(1.4, 0.8)
axins.set_ylim(3, 4)
pp, p1, p2 = inset_locator.mark_inset(ax, axins, loc1=1, loc2=3, color='g', alpha=0.4)
p1.set_linestyle('--')
pp.set_linewidth(2)

if __name__ == "__main__":
    plt.show()
