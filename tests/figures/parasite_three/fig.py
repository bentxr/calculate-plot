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
h = parasite_axes.host_subplot(111, figure=fig)
fig.subplots_adjust(right=0.75)
p1 = h.twinx()
p2 = h.twinx()
p2.spines.right.set_position(['outward', 60])
l1 = h.plot([0, 1, 2], [0, 1, 2])
l2 = p1.plot([0, 1, 2], [0, 3, 2])
l3 = p2.plot([0, 1, 2], [50, 30, 15])
h.set_xlim(0, 2)
h.set_ylim(0, 2)
p1.set_ylim(0, 4)
p2.set_ylim(1, 65)
p1.tick_params(axis='y', colors='r')
p2.set_ylabel('Velocity')

if __name__ == "__main__":
    plt.show()
