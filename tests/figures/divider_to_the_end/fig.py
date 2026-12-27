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
a = fig.add_axes([0.1, 0.1, 0.3, 0.3])
b = fig.add_axes([0.2, 0.1, 0.3, 0.3])
one = axes_size.Scaled(1)
two = axes_size.Scaled(2)
gap = axes_size.Fixed(0.3)
d = axes_grid1.Divider(fig, [0.1, 0.1, 0.8, 0.8], [one, gap, two], [two, gap, one], aspect=False)
l = d.new_locator(nx=0, ny=0, nx1=-1)
m = d.new_locator(2, 2, 3, -1)
a.set_axes_locator(l)
b.set_axes_locator(m)

if __name__ == "__main__":
    plt.show()
