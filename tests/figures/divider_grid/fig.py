# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1
from mpl_toolkits.axes_grid1 import axes_size

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax0 = fig.add_subplot(2, 2, 1)
ax0.plot([1, 2, 4])
x = axes_size.AxesX(ax0, aspect=2)
y = axes_size.AxesY(ax0)
gap = axes_size.Fixed(0.2)
div = axes_grid1.SubplotDivider(fig, 2, 2, 4, horizontal=[x], vertical=[y], aspect=True, anchor='NW')
div.append_size('left', gap)
div.append_size('top', x)
a = div.new_locator(1, 0)
div.append_size('left', x)
b = div.new_locator(0, 0, 1, 2)
div.set_anchor([1, 0.25])
ax1 = fig.add_subplot(2, 2, 4, axes_locator=a)
ax2 = fig.add_axes([0, 0, 1, 1], axes_locator=b)
fig.tight_layout()

if __name__ == "__main__":
    plt.show()
