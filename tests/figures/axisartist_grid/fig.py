# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax = fig.add_subplot(121, axes_class=axisartist.Axes)
ax.plot([1, 2], [10000001, 10000002])
ax.grid(True, color='r', linestyle='--', alpha=0.5)
b = fig.add_subplot(122, axes_class=axisartist.Axes, yscale='log', xscale='log', ylim=[1, 1000], xlim=[2, 300])
b.grid(True, which='both', axis='y')

if __name__ == "__main__":
    plt.show()
