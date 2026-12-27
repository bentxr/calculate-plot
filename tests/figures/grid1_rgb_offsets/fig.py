# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import axes_rgb

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.imshow([[[0.5, 0.2, 0.4], [0.2, 0.8, 0.3]], [[0.9, 0.8, 0.9], [0.6, 0, 1]]])
r, g, b = axes_rgb.make_rgb_axes(ax, pad=0.05)
r.plot([0, 1000000.0], [0, 1])
b.plot([1, 2], [3, 200000.0])

if __name__ == "__main__":
    plt.show()
