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
h = parasite_axes.host_subplot(111)
p = h.twinx()
h.plot([0, 1, 2], [0, 1, 2], label='Density')
p.plot([0, 1, 2], [0, 3, 2], label='Temperature')
h.set_xlabel('Distance')
h.set_ylabel('Density')
p.set_ylabel('Temperature')
h.legend()
p.set_ylim(1, 4)
h.set_title('a host')

if __name__ == "__main__":
    plt.show()
