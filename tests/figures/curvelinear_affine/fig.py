# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from mpl_toolkits import axisartist
from mpl_toolkits.axisartist import grid_finder, grid_helper_curvelinear

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
fl = grid_finder.FixedLocator([-1, 0, 2, 4.5, 7])
df = grid_finder.DictFormatter({0: 'zero', 2: 'two', 4.5: '$4\\frac{1}{2}$'})
t = mtransforms.Affine2D()
t.skew_deg(0, 30)
gh = grid_helper_curvelinear.GridHelperCurveLinear(t)
ax = fig.add_subplot(121, axes_class=axisartist.Axes, grid_helper=gh, xlim=[0, 10], ylim=[0, 10], aspect=1)
ax.grid(True)
t1 = ax.new_floating_axis(0, 3)
ax.axis['t'] = t1
ax.axis["t"].label.set_text('$t=3$')
gi = grid_helper_curvelinear.GridHelperCurveLinear(t, grid_locator1=fl, tick_formatter1=df)
b = fig.add_subplot(122, axes_class=axisartist.Axes, grid_helper=gi, xlim=[8, -2], ylim=[-3, 5])
b.grid(True, axis='x', color='g')
b.axis["right"].major_ticklabels.set_visible(True)

if __name__ == "__main__":
    plt.show()
