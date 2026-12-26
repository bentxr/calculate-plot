# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(9, 3))
cm = colors.ListedColormap(['r', '#00ff0080', '0.3', (0.1, 0.2, 0.9)])
im = a[0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=cm)
fig.colorbar(im)
lim = colors.ListedColormap(['c', 'm', 'y'], name='mine', under='k', over='w', bad='r')
n = colors.BoundaryNorm([2, 4, 6, 8], 3)
i2 = a[1].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=lim, norm=n)
fig.colorbar(i2, extend='both')
i3 = a[2].pcolormesh([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=lim, vmin=2, vmax=9)
fig.colorbar(i3, extend='max')

if __name__ == "__main__":
    plt.show()
