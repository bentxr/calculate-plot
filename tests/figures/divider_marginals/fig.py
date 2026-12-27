# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=[5.5, 5.5])
ax.scatter([1, 2, 3, 4, 5, 6], [2, 1, 4, 3, 6, 5])
ax.set_aspect(1.0)
divider = axes_grid1.make_axes_locatable(ax)
above = divider.append_axes('top', 1.2, pad=0.1, sharex=ax)
beside = divider.append_axes('right', 1.2, pad=0.1, sharey=ax)
above.hist([1, 2, 3, 4, 5, 6], bins=3)
beside.hist([2, 1, 4, 3, 6, 5], bins=3, orientation='horizontal')
above.tick_params(axis='x', labelbottom=False)
beside.tick_params(axis='y', labelleft=False)

if __name__ == "__main__":
    plt.show()
