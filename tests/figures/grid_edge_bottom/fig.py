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
grid = axes_grid1.AxesGrid(fig, [1, 1, 1], [2, 3], axes_pad=0.15, cbar_mode='edge', cbar_location='bottom', cbar_size='8%', cbar_pad='4%')
im0 = grid[0].imshow([[0, 5, 10, 2], [3, 8, 0, 5], [6, 11, 3, 8]])
im1 = grid[1].imshow([[0, 10, 7, 4], [6, 3, 0, 10], [12, 9, 6, 3]])
im2 = grid[2].imshow([[0, 2, 4, 6], [9, 11, 0, 2], [5, 7, 9, 11]])
im3 = grid[3].imshow([[0, 7, 1, 8], [12, 6, 0, 7], [11, 5, 12, 6], [10, 4, 11, 5]])
im4 = grid[4].imshow([[0, 12, 11, 10], [2, 1, 0, 12], [4, 3, 2, 1], [6, 5, 4, 3]])
im5 = grid[5].imshow([[0, 4, 8, 12], [5, 9, 0, 4], [10, 1, 5, 9], [2, 6, 10, 1]])
grid.cbar_axes[0].colorbar(im0)
grid.cbar_axes[1].colorbar(im1)
grid.cbar_axes[2].colorbar(im2)

if __name__ == "__main__":
    plt.show()
