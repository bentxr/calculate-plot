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

plt.rcParams.update({
    'axes.autolimit_mode': 'round_numbers',
})
fig = plt.figure()
deg = mtransforms.Affine2D()
deg.scale(0.017453292519943295, 1)
pol = PolarAxes.PolarTransform()
gh = floating_axes.GridHelperCurveLinear(deg + pol, extremes=[0, 200, 0.5, 30.5])
ax = fig.add_subplot(111, axes_class=floating_axes.FloatingAxes, grid_helper=gh)
ax.grid(True)

if __name__ == "__main__":
    plt.show()
