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
ax = fig.add_subplot(1, 2, 1)
b = fig.add_subplot(1, 2, 2)
ax.plot([0, 9], [0, 9])
b.plot([4, 6], [4, 5])
inset_locator.mark_inset(ax, b, 1, 4)

if __name__ == "__main__":
    plt.show()
