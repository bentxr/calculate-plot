# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[6, 3])
a0 = fig.add_subplot(1, 2, 1, axes_class=axisartist.Axes)
a0.minorticks_on()
a0.grid(True, which='both', alpha=0.5, linewidth=2)
a1 = fig.add_subplot(1, 2, 2, axes_class=axisartist.Axes)
a1.minorticks_on()
a1.grid(True, which='minor', alpha=0.5, linewidth=2)

if __name__ == "__main__":
    plt.show()
