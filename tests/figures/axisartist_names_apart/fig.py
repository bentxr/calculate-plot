# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[8, 4])
a0 = fig.add_subplot(1, 2, 1, axes_class=axisartist.Axes)
a0.minorticks_on()
a0.set(xlabel='across', ylabel='up')
a0.axis["left"].major_ticks.set_ticksize(20)
a0.axis["left"].major_ticks.set_tick_direction('out')
a0.axis["left"].minor_ticks.set_ticksize(20)
a0.axis["left"].minor_ticks.set_tick_direction('out')
a0.axis["left"].set_axislabel_direction('-')
a0.axis["bottom"].major_ticks.set_ticksize(20)
a0.axis["bottom"].major_ticks.set_tick_direction('out')
a0.axis["bottom"].minor_ticks.set_ticksize(20)
a0.axis["bottom"].minor_ticks.set_tick_direction('out')
a0.axis["bottom"].set_axislabel_direction('-')
a1 = fig.add_subplot(1, 2, 2, axes_class=axisartist.Axes)
a1.minorticks_on()
a1.set(xlabel='across', ylabel='up')
a1.axis["left"].major_ticks.set_ticksize(20)
a1.axis["left"].major_ticks.set_tick_direction('in')
a1.axis["left"].major_ticks.set_visible(False)
a1.axis["left"].minor_ticks.set_ticksize(20)
a1.axis["left"].minor_ticks.set_tick_direction('in')
a1.axis["left"].minor_ticks.set_visible(False)
a1.axis["left"].set_axislabel_direction('-')
a1.axis["bottom"].major_ticks.set_ticksize(20)
a1.axis["bottom"].major_ticks.set_tick_direction('in')
a1.axis["bottom"].major_ticks.set_visible(False)
a1.axis["bottom"].minor_ticks.set_ticksize(20)
a1.axis["bottom"].minor_ticks.set_tick_direction('in')
a1.axis["bottom"].minor_ticks.set_visible(False)
a1.axis["bottom"].set_axislabel_direction('-')

if __name__ == "__main__":
    plt.show()
