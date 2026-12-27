# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[5, 5])
grid = axes_grid1.Grid(fig, [0.1, 0.1, 0.8, 0.8], [2, 2], direction='column', share_all=True, label_mode='1', aspect=True)
grid[1].plot([0, 4], [0, 2])
grid.set_axes_pad([0.2, 0.4])
grid.axes_column[1][0].set_facecolor('lightblue')

if __name__ == "__main__":
    plt.show()
