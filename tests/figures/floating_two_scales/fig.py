# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from matplotlib.projections import PolarAxes
from mpl_toolkits.axisartist import angle_helper, floating_axes, grid_finder

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
l1 = angle_helper.LocatorHMS(4)
f1 = angle_helper.FormatterHMS()
l2 = grid_finder.MaxNLocator(3)
gh = floating_axes.GridHelperCurveLinear(deg + pol, extremes=[120, 225, 0, 14000], grid_locator1=l1, grid_locator2=l2, tick_formatter1=f1, tick_formatter2=None)
ax = fig.add_subplot(111, axes_class=floating_axes.FloatingAxes, grid_helper=gh)
ax.plot([0, 1], [0, 1])
ax.clear()
ax.grid(True)
deg2 = mtransforms.Affine2D()
deg2.scale(0.017453292519943295, 1000)
l3 = grid_finder.FixedLocator([3, 6, 9, 12])
gh2 = floating_axes.GridHelperCurveLinear(deg2 + pol, extremes=[120, 225, 0, 14], grid_locator2=l3)
r = gh2.new_fixed_axis('right', axes=ax)
ax.axis['right'] = r
r.label.set_text('thousands')
z = gh.new_floating_axis(1, 7000, axes=ax)
ax.axis['z'] = z
z.label.set_text('z')
h = z.get_helper()
h.set_extremes(150, 200)

if __name__ == "__main__":
    plt.show()
