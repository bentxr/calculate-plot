# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
import numpy as np
from matplotlib.projections import PolarAxes
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import angle_helper, grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
swap = mtransforms.Affine2D(np.array([[0, 0.017453292519943295, 0], [1, 0, 0], [0, 0, 1]], dtype=np.float64))
pol = PolarAxes.PolarTransform()
ef = angle_helper.ExtremeFinderCycle(20, 20, lon_cycle=None, lat_cycle=360, lon_minmax=[0, 1000], lat_minmax=None)
l = angle_helper.LocatorDMS(8)
f = angle_helper.FormatterDMS()
gh = grid_helper_curvelinear.GridHelperCurveLinear(swap + pol, extreme_finder=ef, grid_locator2=l, tick_formatter2=f)
ax = fig.add_subplot(111, axes_class=axisartist.Axes, grid_helper=gh)
ax.set(xlim=[-3, 5], ylim=[-4, 6], aspect=1)
ax.grid(True)
centre = ax.new_floating_axis(0, 0)
ax.axis['centre'] = centre
ax.axis["centre"].label.set_text('centre')
two = ax.new_floating_axis(0, 2)
ax.axis['two'] = two
ax.axis["two"].label.set_text('two')
sixty = ax.new_floating_axis(1, 60)
ax.axis['sixty'] = sixty
ax.axis["sixty"].label.set_text('sixty')

if __name__ == "__main__":
    plt.show()
