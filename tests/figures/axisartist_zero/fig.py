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
ax = fig.add_subplot(111, axes_class=axisartist.SubplotZero)
ax.axis["xzero", "yzero"].set_visible(True)
ax.axis["xzero"].set_axisline_style('-|>')
ax.axis["yzero"].set_axisline_style('->', size=1.5)
ax.axis["left", "right", "bottom", "top"].set_visible(False)
ax.plot([-0.5, 0, 1], [-1, 2, 1])

if __name__ == "__main__":
    plt.show()
