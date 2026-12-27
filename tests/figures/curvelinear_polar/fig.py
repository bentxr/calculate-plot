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
ax.axis["right"].major_ticklabels.set_visible(True)
ax.axis["top"].major_ticklabels.set_visible(True)
ax.set(aspect=1, xlim=[-5, 12], ylim=[-5, 10])
ax.grid(True, zorder=0)
lat = ax.new_floating_axis(0, 60)
ax.axis['lat'] = lat
ax.axis["lat"].label.set_text('sixty')
lon = ax.new_floating_axis(1, 6)
ax.axis['lon'] = lon
ax.axis["lon"].label.set_text('six')
aux = ax.get_aux_axes(deg + pol)
aux.plot([0, 30, 90, 120], [10, 5, 8, 3], linewidth=2)

if __name__ == "__main__":
    plt.show()
