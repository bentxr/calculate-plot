# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax = fig.add_subplot(121, axes_class=axisartist.Axes, xlim=[-2, 5])
ax.axis["right"].set_visible(False)
ax.axis["top"].toggle(ticklabels=True, label=True)
ax.axis["left"].label.set_text('left')
ax.axis["left"].label.set_color('r')
ax.axis["bottom"].major_ticklabels.set_rotation(30)
ax.axis["bottom"].major_ticklabels.set_color('b')
ax.axis["bottom"].major_ticks.set_ticksize(10)
ax.axis["bottom"].major_ticks.set_tick_direction('in')
ax.set_xlabel('shared')
b = fig.add_axes([0.6, 0.2, 0.3, 0.6], axes_class=axisartist.Axes)
b.axis["left"].set_axis_direction('right')
b.axis["bottom"].set_ticklabel_direction('-')
b.axis["left"].set_label('turned')
b.axis["left"].set_axislabel_direction('+')
b.axis["top"].invert_ticklabel_direction()
b.axis["top"].major_ticklabels.set_visible(True)

if __name__ == "__main__":
    plt.show()
