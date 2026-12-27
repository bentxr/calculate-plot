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

fig = plt.figure()
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
ef = angle_helper.ExtremeFinderCycle(20, 20, lon_cycle=360, lat_cycle=None, lon_minmax=None, lat_minmax=[0, 1000])
l1 = angle_helper.LocatorDMS(12)
f1 = angle_helper.FormatterDMS()
gh = grid_helper_curvelinear.GridHelperCurveLinear(deg + pol, extreme_finder=ef, grid_locator1=l1, tick_formatter1=f1)
ax = fig.add_subplot(111, axes_class=axisartist.HostAxes, grid_helper=gh)
ax.plot([0, 1], [0, 1])
ax.clear()
ax.set(aspect=1, xlim=[-5, 12], ylim=[-5, 10])
ax.grid(True)
b = gh.new_fixed_axis('bottom', nth_coord=1, axes=ax)
ax.axis['bottom'] = b
r = gh.new_fixed_axis('right', nth_coord=0, axes=ax, axis_direction='right')
ax.axis['right'] = r
lat = gh.new_floating_axis(0, 45, axes=ax)
ax.axis['lat'] = lat
lat.label.set_text('from 2 to 12')
h1 = lat.get_helper()
h1.set_extremes(2, 12)
lon = gh.new_floating_axis(1, 6, axes=ax, axis_direction='bottom')
ax.axis['lon'] = lon
lon.label.set_text('to 90')
h2 = lon.get_helper()
h2.set_extremes(None, 90)

if __name__ == "__main__":
    plt.show()
