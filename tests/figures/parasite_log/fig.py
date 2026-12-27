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
h = parasite_axes.host_subplot(111, xscale='log', xlim=[1, 1000])
p = h.twinx()
h.plot([1, 10, 500], [1, 2, 3])
p.semilogy([1, 10, 500], [10, 200, 3000], 'g')
h.grid(True)

if __name__ == "__main__":
    plt.show()
