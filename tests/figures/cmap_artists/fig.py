# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3)
m = colors.LinearSegmentedColormap.from_list('mine', ['y', 'k', 'c'], over='r')
sc = a[0, 0].scatter([1, 2, 3, 4], [1, 3, 2, 4], c=[1, 2, 3, 4], cmap=m, vmax=3)
fig.colorbar(sc)
a[0, 0].scatter([1, 2, 3], [4, 4, 4], c=[1, 10, 100], norm='log', marker='s')
a[0, 1].contour([[9, 9, 9, 9, 9, 9, 9, 9], [1, 2, 3, 4, 5, 6, 7, 8], [-5, -3, -1, 1, 3, 5, 7, 9], [-9, -6, -3, 0, 3, 6, 9, 12], [-11, -7, -3, 1, 5, 9, 13, 17], [-11, -6, -1, 4, 9, 14, 19, 24], [-9, -3, 3, 9, 15, 21, 27, 33]], cmap=m)
a[0, 2].hexbin([1, 2, 3, 3, 2, 1, 1], [1, 2, 3, 1, 2, 2, 1], gridsize=4, cmap=m)
im = a[1, 0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]])
im.set_cmap(m)
im.set_clim(0, 7)
a[1, 1].tripcolor([0, 1, 2, 0.5], [0, 1, 0, 2], [1, 2, 3, 4], cmap=m)
a[1, 2].pcolormesh([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], shading='gouraud', cmap=m)
plt.sca(a[1, 2])
pl = plt.get_cmap('plasma')
pg = pl.with_extremes(over='g')
plt.set_cmap(pg)
a[1, 2].pcolormesh([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], vmax=5)

if __name__ == "__main__":
    plt.show()
