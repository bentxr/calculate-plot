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
ax = fig.add_subplot(111, axes_class=axisartist.Axes, ylim=[-1, 3], xlim=[0, 10])
f = ax.new_floating_axis(0, 1.5)
ax.axis['y=1.5'] = f
ax.axis["y=1.5"].toggle(all=False)
ax.axis["y=1.5"].label.set_text('here')
ax.axis["y=1.5"].toggle(ticks=True, label=True)
g = ax.new_floating_axis(1, 4, axis_direction='left')
ax.axis['x4'] = g
h = ax.new_fixed_axis(loc='right', offset=[40, 0])
ax.axis['right2'] = h
fig.subplots_adjust(right=0.8)
gone = ax.new_floating_axis(0, 9)
ax.axis['out'] = gone

if __name__ == "__main__":
    plt.show()
