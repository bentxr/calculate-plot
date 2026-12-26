# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib as mpl
import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(6, 4))
cax = fig.add_axes((0.1, 0.3, 0.8, 0.1))
n = colors.BoundaryNorm([0, 1, 3, 6], 256)
a = mpl.cm.ScalarMappable(cmap='viridis', norm=n)
fig.colorbar(a, cax=cax, orientation='horizontal', extend='both')

if __name__ == "__main__":
    plt.show()
