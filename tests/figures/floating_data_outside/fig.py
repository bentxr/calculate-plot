# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from mpl_toolkits.axisartist import floating_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
t = mtransforms.Affine2D()
t.rotate_deg(20)
gh = floating_axes.GridHelperCurveLinear(t, extremes=[0, 4, 0, 3])
ax = fig.add_subplot(111, axes_class=floating_axes.FloatingAxes, grid_helper=gh)
ax.plot([-9, 1, 9], [-8, 2, 12])

if __name__ == "__main__":
    plt.show()
