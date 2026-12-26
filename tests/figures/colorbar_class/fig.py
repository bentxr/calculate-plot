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

fig = plt.figure(figsize=(6, 5))
c0 = fig.add_axes((0.1, 0.1, 0.8, 0.06))
c1 = fig.add_axes((0.1, 0.28, 0.8, 0.06))
c2 = fig.add_axes((0.1, 0.45999999999999996, 0.8, 0.06))
c3 = fig.add_axes((0.1, 0.64, 0.8, 0.06))
c4 = fig.add_axes((0.1, 0.82, 0.8, 0.06))
n = colors.BoundaryNorm([1, 2, 4, 7, 8], 256)
mpl.colorbar.Colorbar(c0, orientation='horizontal')
b = mpl.colorbar.Colorbar(c1, cmap='cool', norm=n, extend='both', extendfrac='auto', spacing='uniform', orientation='horizontal')
b.set_label('units')
mpl.colorbar.Colorbar(ax=c2, cmap='bone', location='top', ticks=[0, 0.3, 1])
sm = mpl.cm.ScalarMappable('log', 'plasma')
sm.set_clim(1, 1000)
mpl.colorbar.Colorbar(c3, sm, orientation='horizontal')
mpl.colorbar.Colorbar(c4, norm=n, cmap='viridis', boundaries=[0, 1, 2, 4, 7, 8, 9], extend='both', ticks=[1, 2, 4, 7, 8], spacing='proportional', orientation='horizontal')

if __name__ == "__main__":
    plt.show()
