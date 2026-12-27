# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from matplotlib.projections import PolarAxes
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import angle_helper, grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[6, 5])
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
ef = angle_helper.ExtremeFinderCycle(20, 20, lon_cycle=360, lat_cycle=None, lon_minmax=None, lat_minmax=[0, 1000])
gh = grid_helper_curvelinear.GridHelperCurveLinear(deg + pol, extreme_finder=ef)
ax = fig.add_axes([0.3, 0.3, 0.35, 0.3], axes_class=axisartist.HostAxes, grid_helper=gh)
ax.set(xlim=[-3, 2], ylim=[-2, 4])
x10 = ax.new_floating_axis(0, 10)
ax.axis['x10'] = x10
x100 = ax.new_floating_axis(0, 100)
ax.axis['x100'] = x100
x190 = ax.new_floating_axis(0, 190)
ax.axis['x190'] = x190
x280 = ax.new_floating_axis(0, 280)
ax.axis['x280'] = x280
r = ax.new_floating_axis(1, 3)
ax.axis['r'] = r
fig.savefig('figure', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
