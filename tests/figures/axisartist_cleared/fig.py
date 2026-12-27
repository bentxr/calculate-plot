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
ax = fig.add_subplot(121, axes_class=axisartist.AxesZero)
ax.plot([1, 2], [3, 4])
ax.axis["left"].set_visible(False)
ax.clear()
ax.axis["xzero"].set_visible(True)
ax.plot([-1, 2], [-3, 4])
ax2 = fig.add_subplot(122, axes_class=axisartist.Axes)
ax2.toggle_axisline(False)
ax2.cla()
ax2.plot([1, 2], [2, 1])

if __name__ == "__main__":
    plt.show()
