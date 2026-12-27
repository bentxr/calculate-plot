# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.plot([0, 3], [1, 2])
divider = axes_grid1.make_axes_locatable(ax)
a0 = divider.append_axes('left', '20%')
a1 = divider.append_axes('bottom', 0.5, pad=0.3)
a2 = divider.append_axes('right', '10%', pad='5%')
a3 = divider.append_axes('top', '15%')
a4 = divider.append_axes('left', 0.2, pad=0.4)
a5 = divider.append_axes('bottom', '5%', pad=0)

if __name__ == "__main__":
    plt.show()
