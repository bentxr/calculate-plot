# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
t = mtransforms.Affine2D()
gh = grid_helper_curvelinear.GridHelperCurveLinear(t)
ax = fig.add_axes([0.25, 0.25, 0.5, 0.5], axes_class=axisartist.Axes, grid_helper=gh)
ax.set(xlim=[0, 4], ylim=[0, 8])
west = ax.new_floating_axis(0, 0)
ax.axis['west'] = west
ax.axis["west"].label.set_text('west')
east = ax.new_floating_axis(0, 4)
ax.axis['east'] = east
ax.axis["east"].label.set_text('east')
south = ax.new_floating_axis(1, 0)
ax.axis['south'] = south
ax.axis["south"].label.set_text('south')
north = ax.new_floating_axis(1, 8)
ax.axis['north'] = north
ax.axis["north"].label.set_text('north')

if __name__ == "__main__":
    plt.show()
