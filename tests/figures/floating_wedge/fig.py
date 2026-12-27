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
ax = fig.add_subplot(121, axes_class=floating_axes.FloatingAxes, grid_helper=gh)
ax.axis["left"].set_axis_direction('bottom')
ax.axis["right"].set_axis_direction('top')
ax.axis["bottom"].set_visible(False)
ax.axis["top"].set_axis_direction('bottom')
ax.axis["top"].toggle(ticklabels=True, label=True)
ax.axis["top"].major_ticklabels.set_axis_direction('top')
ax.axis["top"].label.set_axis_direction('top')
ax.axis["left"].label.set_text('cz')
ax.axis["top"].label.set_text('hours')
ax.grid(True)
aux = ax.get_aux_axes(deg + pol)
aux.scatter([130, 180, 220, 240], [3000, 9000, 13000, 8000])
t = mtransforms.Affine2D()
t.scale(2, 1)
t.rotate_deg(30)
g2 = floating_axes.GridHelperCurveLinear(t, [-0.5, 3.5, 0, 4])
b = fig.add_subplot(122, axes_class=floating_axes.FloatingSubplot, grid_helper=g2)
baux = b.get_aux_axes(t)
baux.bar([0, 1, 2, 3], [3, 2, 1, 3])
mid = b.new_floating_axis(1, 2)
b.axis['mid'] = mid

if __name__ == "__main__":
    plt.show()
