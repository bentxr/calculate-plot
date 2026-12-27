# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from matplotlib.projections import PolarAxes
from mpl_toolkits.axisartist import floating_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(layout='tight')
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
gh = floating_axes.GridHelperCurveLinear(deg + pol, [0, 90, 1, 2])
ax = fig.add_subplot(111, axes_class=floating_axes.FloatingAxes, grid_helper=gh, facecolor='0.9')
ax.axis["left"].label.set_text('r')
ax.set_title('quarter')

if __name__ == "__main__":
    plt.show()
