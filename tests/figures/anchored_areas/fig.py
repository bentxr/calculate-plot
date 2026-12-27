# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
from mpl_toolkits.axes_grid1 import anchored_artists

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
ax = fig.add_subplot()
ada = anchored_artists.AnchoredDrawingArea(40, 20, 0, 0, loc='upper right', pad=0.0, frameon=False)
p1 = mpatches.Circle([10, 10], 10)
ada.drawing_area.add_artist(p1)
p2 = mpatches.Circle([30, 10], 5, fc='r')
ada.drawing_area.add_artist(p2)
ax.add_artist(ada)
box = anchored_artists.AnchoredAuxTransformBox(ax.transData, loc='upper left')
el = mpatches.Ellipse([0, 0], 0.1, 0.4, angle=45)
box.drawing_area.add_artist(el)
ax.add_artist(box)

if __name__ == "__main__":
    plt.show()
