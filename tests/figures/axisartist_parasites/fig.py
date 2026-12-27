# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import parasite_axes
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
h = parasite_axes.host_subplot(111, axes_class=axisartist.Axes)
fig.subplots_adjust(right=0.75)
p1 = h.twinx()
p2 = h.twinx()
n = p2.new_fixed_axis(loc='right', offset=[60, 0])
p2.axis['right'] = n
p1.axis["right"].toggle(all=True)
p2.axis["right"].toggle(all=True)
h.plot([0, 1, 2], [0, 1, 2], label='Density')
p1.plot([0, 1, 2], [0, 3, 2], label='Temperature')
p2.plot([0, 1, 2], [50, 30, 15], label='Velocity')
h.set(xlim=[0, 2], ylim=[0, 2], xlabel='Distance', ylabel='Density')
p1.set(ylim=[0, 4], ylabel='Temperature')
p2.set(ylim=[1, 65], ylabel='Velocity')
h.legend()
p1.axis["right"].label.set_color('g')

if __name__ == "__main__":
    plt.show()
