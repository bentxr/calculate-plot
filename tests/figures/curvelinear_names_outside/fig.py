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

fig = plt.figure(figsize=[8, 5])
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
ef0 = angle_helper.ExtremeFinderCycle(20, 20, lon_cycle=360, lat_cycle=None, lon_minmax=None, lat_minmax=[0, 1000])
l0 = angle_helper.LocatorDMS(12)
f0 = angle_helper.FormatterDMS()
gh0 = grid_helper_curvelinear.GridHelperCurveLinear(deg + pol, extreme_finder=ef0, grid_locator1=l0, tick_formatter1=f0)
a0 = fig.add_subplot(1, 2, 1, axes_class=axisartist.HostAxes, grid_helper=gh0)
a0.set(xlim=[-1, 2], ylim=[-1, 8])
x00 = a0.new_floating_axis(0, 0)
a0.axis['x00'] = x00
a0.axis["x00"].label.set_text('at 0')
x090 = a0.new_floating_axis(0, 90)
a0.axis['x090'] = x090
a0.axis["x090"].label.set_text('at 90')
x0180 = a0.new_floating_axis(0, 180)
a0.axis['x0180'] = x0180
a0.axis["x0180"].label.set_text('at 180')
x0270 = a0.new_floating_axis(0, 270)
a0.axis['x0270'] = x0270
a0.axis["x0270"].label.set_text('at 270')
ef1 = angle_helper.ExtremeFinderCycle(20, 20, lon_cycle=360, lat_cycle=None, lon_minmax=None, lat_minmax=[0, 1000])
l1 = angle_helper.LocatorDMS(12)
f1 = angle_helper.FormatterDMS()
gh1 = grid_helper_curvelinear.GridHelperCurveLinear(deg + pol, extreme_finder=ef1, grid_locator1=l1, tick_formatter1=f1)
a1 = fig.add_subplot(1, 2, 2, axes_class=axisartist.HostAxes, grid_helper=gh1)
a1.set(xlim=[-1, 8], ylim=[-1, 2])
x10 = a1.new_floating_axis(0, 0)
a1.axis['x10'] = x10
a1.axis["x10"].label.set_text('at 0')
x190 = a1.new_floating_axis(0, 90)
a1.axis['x190'] = x190
a1.axis["x190"].label.set_text('at 90')
x1180 = a1.new_floating_axis(0, 180)
a1.axis['x1180'] = x1180
a1.axis["x1180"].label.set_text('at 180')
x1270 = a1.new_floating_axis(0, 270)
a1.axis['x1270'] = x1270
a1.axis["x1270"].label.set_text('at 270')

if __name__ == "__main__":
    plt.show()
