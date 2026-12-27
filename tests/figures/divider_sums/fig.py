# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1
from mpl_toolkits.axes_grid1 import axes_divider
from mpl_toolkits.axes_grid1 import axes_size

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[6, 3])
one = axes_size.Scaled(1)
two = axes_size.Scaled(2)
gap = axes_size.Fixed(0.2)
tall = axes_size.Fixed(0.4)
more = axes_size.Add(two, gap)
most = axes_size.Add(more, one)
both = axes_size.Add(gap, tall)
half = axes_size.Fraction(0.5, None)
step = axes_size.Add(one, tall)
d0 = axes_divider.HBoxDivider(fig, 2, 2, 1, horizontal=[one, both, more], vertical=[most, step, more])
l00 = d0.new_locator(0)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='00', axes_locator=l00)
l02 = d0.new_locator(2)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='02', axes_locator=l02)
d1 = axes_divider.VBoxDivider(fig, 1, 6, 4, horizontal=[most, step, more], vertical=[one, both, more])
l10 = d1.new_locator(0)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='10', axes_locator=l10)
l12 = d1.new_locator(2)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='12', axes_locator=l12)
d2 = axes_grid1.Divider(fig, [0.75, 0.1, 0.2, 0.8], [one], [one, both, most, half], aspect=False)
l20 = d2.new_locator(0, 0)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='20', axes_locator=l20)
l22 = d2.new_locator(0, 2)
fig.add_axes([0.1, 0.1, 0.1, 0.1], label='22', axes_locator=l22)

if __name__ == "__main__":
    plt.show()
