# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(layout='tight')
ax = fig.add_subplot(121, axes_class=axisartist.Axes)
ax.set_ylabel('y label')
ax.axis["bottom"].label.set_pad(12)
ax.set_xlabel('x label')
b = fig.add_subplot(122, axes_class=axisartist.SubplotZero)
b.axis["xzero"].set_visible(True)
b.axis["bottom"].set_axisline_style('-|>,size=2')
b.minorticks_on()

if __name__ == "__main__":
    plt.show()
