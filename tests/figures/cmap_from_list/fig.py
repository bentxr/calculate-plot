# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 2)
c1 = colors.LinearSegmentedColormap.from_list('one', ['w', 'orange', 'b'])
c2 = colors.LinearSegmentedColormap.from_list('two', [(0, 'red'), (0.3, '0.5'), (1, (0, 0, 1, 0.4))], N=7)
c3 = colors.LinearSegmentedColormap.from_list('three', ['k', 'w'], gamma=2.0, under='r')
a[0, 0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=c1)
im = a[0, 1].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=c2)
fig.colorbar(im)
a[1, 0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=c3, vmin=3)
c1r = c1.reversed()
a[1, 1].contourf([[9, 9, 9, 9, 9, 9, 9, 9], [1, 2, 3, 4, 5, 6, 7, 8], [-5, -3, -1, 1, 3, 5, 7, 9], [-9, -6, -3, 0, 3, 6, 9, 12], [-11, -7, -3, 1, 5, 9, 13, 17], [-11, -6, -1, 4, 9, 14, 19, 24], [-9, -3, 3, 9, 15, 21, 27, 33]], cmap=c1r, levels=5)

if __name__ == "__main__":
    plt.show()
