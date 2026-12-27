# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import inset_locator

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[6, 5])
ax = fig.add_subplot()
a = inset_locator.inset_axes(ax, 2.0, 1.0)
b = inset_locator.inset_axes(ax, '40%', '30%', loc=3, borderpad=1)
c = inset_locator.inset_axes(ax, 1.0, 1.2, bbox_to_anchor=[200, 250], loc='lower left', borderpad=0)
d = inset_locator.inset_axes(ax, '20%', 0.5, loc='center right', borderpad=[2, 1])
a.plot([1, 3, 2])
d.set_xticks([])

if __name__ == "__main__":
    plt.show()
