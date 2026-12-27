# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
grid = axes_grid1.Grid(fig, 111, [2, 3], n_axes=5, axes_pad=[0.3, 0.15], label_mode='L')
grid[0].plot([1, 2, 3], [0, 0, 1])
grid[1].plot([1, 2, 3], [1, 2, 1])
grid[2].plot([1, 2, 3], [2, 4, 1])
grid[3].plot([1, 2, 3], [3, 6, 1])
grid[4].plot([1, 2, 3], [4, 8, 1])
grid.axes_row[1][0].set_xlabel('x')
grid.axes_llc.set_ylabel('y')

if __name__ == "__main__":
    plt.show()
