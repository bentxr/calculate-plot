# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import inset_locator

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(layout='tight')
ax = fig.add_subplot()
a = inset_locator.inset_axes(ax, 1.3, 0.9, axes_kwargs={'facecolor': 'lightyellow', 'xlim': [0, 5], 'title': 'in'})
ax.set_xlabel('x')

if __name__ == "__main__":
    plt.show()
