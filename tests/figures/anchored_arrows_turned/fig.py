# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import anchored_artists

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[5, 7])
ax = fig.add_subplot()
a = anchored_artists.AnchoredDirectionArrows(ax.transAxes, 'E', '$N_2$', loc='lower right', color='w', aspect_ratio=-1, sep_x=-0.05, sep_y=0.02, text_props={'ec': 'r', 'fc': 'b', 'alpha': 0.4}, arrow_props={'ec': 'g', 'fc': 'y'}, angle=20, head_width=8, back_length=0.3, frameon=True)
ax.add_artist(a)
b = anchored_artists.AnchoredDirectionArrows(ax.transAxes, 'a \\$', 'b', 0.3, 0.1, 'center', 0, 0.5, fontproperties={'family': 'monospace', 'weight': 'bold'}, color='k')
ax.add_artist(b)

if __name__ == "__main__":
    plt.show()
