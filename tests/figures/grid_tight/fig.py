# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(layout='tight')
grid = axes_grid1.ImageGrid(fig, 122, nrows_ncols=[1, 2], cbar_mode='each', label_mode='keep')
im0 = grid[0].imshow([[0, 5], [3, 8], [6, 11], [9, 1], [12, 4], [2, 7]])
im1 = grid[1].imshow([[0, 5], [3, 8], [6, 11], [9, 1], [12, 4]])
d = grid.get_divider()
d.set_anchor('S')
grid.set_aspect(True)
ax = fig.add_subplot(1, 2, 1)
ax.plot([1, 2])

if __name__ == "__main__":
    plt.show()
