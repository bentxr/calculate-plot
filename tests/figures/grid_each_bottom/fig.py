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
grid = axes_grid1.ImageGrid(fig, 121, nrows_ncols=[2, 2], axes_pad=[0.6, 0.5], cbar_mode='each', cbar_location='bottom', cbar_pad=0.05, share_all=True, label_mode='1')
im0 = grid[0].imshow([[0, 5, 10, 2], [3, 8, 0, 5], [6, 11, 3, 8], [9, 1, 6, 11]])
grid.cbar_axes[0].colorbar(im0)
im1 = grid[1].imshow([[0, 10, 7, 4], [6, 3, 0, 10], [12, 9, 6, 3], [5, 2, 12, 9]])
grid.cbar_axes[1].colorbar(im1)
im2 = grid[2].imshow([[0, 2, 4, 6], [9, 11, 0, 2], [5, 7, 9, 11], [1, 3, 5, 7]])
grid.cbar_axes[2].colorbar(im2)
im3 = grid[3].imshow([[0, 7, 1, 8], [12, 6, 0, 7], [11, 5, 12, 6], [10, 4, 11, 5]])
grid.cbar_axes[3].colorbar(im3)

if __name__ == "__main__":
    plt.show()
