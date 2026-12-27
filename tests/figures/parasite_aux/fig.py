# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import parasite_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
h = parasite_axes.host_subplot([0.1, 0.1, 0.7, 0.8])
h.imshow([[0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3], [3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6], [6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9], [9, 1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12], [12, 4, 9, 1, 6, 11, 3, 8, 0, 5, 10, 2], [2, 7, 12, 4, 9, 1, 6, 11, 3, 8, 0, 5], [5, 10, 2, 7, 12, 4, 9, 1, 6, 11, 3, 8], [8, 0, 5, 10, 2, 7, 12, 4, 9, 1, 6, 11], [11, 3, 8, 0, 5, 10, 2, 7, 12, 4, 9, 1], [1, 6, 11, 3, 8, 0, 5, 10, 2, 7, 12, 4]])
u = h.get_aux_axes(h.transAxes, viewlim_mode=None)
e = h.get_aux_axes()
e.plot([2, 8], [3, 7])
h.plot([1, 5], [8, 2])
e.scatter([4, 5], [4, 6], zorder=5)
e.set_title('hidden')
h.legend(labels=['a', 'b'])

if __name__ == "__main__":
    plt.show()
