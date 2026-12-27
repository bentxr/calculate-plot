# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[5, 4])
ax = fig.add_subplot(axes_class=axisartist.Axes, xlim=[0, 1], ylim=[0, 1])
far = ax.new_floating_axis(0, 1.8)
ax.axis['far'] = far
near = ax.new_floating_axis(1, 0.4)
ax.axis['near'] = near
ax.axis["far"].toggle(all=False)
ax.axis["far"].line.set_visible(True)
fig.savefig('figure', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
