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
grid = axes_grid1.ImageGrid(fig, [0.1, 0.1, 0.8, 0.8], [2, 2], axes_pad=0.05, cbar_mode='single', cbar_location='bottom', cbar_size=0.2, label_mode='all')
im0 = grid[0].imshow([[0, 5, 10, 2, 7], [3, 8, 0, 5, 10], [6, 11, 3, 8, 0], [9, 1, 6, 11, 3]])
im1 = grid[1].imshow([[0, 10, 7, 4, 1], [6, 3, 0, 10, 7], [12, 9, 6, 3, 0], [5, 2, 12, 9, 6]])
im2 = grid[2].imshow([[0, 2, 4, 6, 8], [9, 11, 0, 2, 4], [5, 7, 9, 11, 0], [1, 3, 5, 7, 9]])
im3 = grid[3].imshow([[0, 7, 1, 8, 2], [12, 6, 0, 7, 1], [11, 5, 12, 6, 0], [10, 4, 11, 5, 12]])
grid[0].cax.colorbar(im0)

if __name__ == "__main__":
    plt.show()
