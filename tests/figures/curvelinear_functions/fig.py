# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
gh = grid_helper_curvelinear.GridHelperCurveLinear([lambda x, y: (x, y - x), lambda x, y: (x, y + x)])
ax = fig.add_subplot(121, axes_class=axisartist.HostAxes, grid_helper=gh, xlim=[0, 10], ylim=[0, 10], aspect=1)
ax.grid(True)
f = ax.new_floating_axis(1, -2)
ax.axis['f'] = f
g2 = grid_helper_curvelinear.GridHelperCurveLinear([lambda x, y: (np.sqrt(x) * 2, y ** 3 / 10), lambda x, y: ((x / 2) ** 2, np.cbrt(y * 10))])
b = fig.add_subplot(122, axes_class=axisartist.Axes, grid_helper=g2, xlim=[0.5, 4], ylim=[-5, 8])
b.grid(True)
h = b.new_floating_axis(0, 2)
b.axis['h'] = h

if __name__ == "__main__":
    plt.show()
