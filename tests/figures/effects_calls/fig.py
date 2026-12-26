# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(12, 10))
n = patheffects.Normal()
ws = patheffects.withStroke(linewidth=4, foreground='0.6')
sp = patheffects.SimplePatchShadow()
ls = patheffects.SimpleLineShadow()
sg = patheffects.SimplePatchShadow(shadow_rgbFace='0.3')
axs[0, 0].hlines([1, 2], 0, [1, 2], path_effects=[ws])
axs[0, 0].vlines([0.5], 0, 3, colors='r', path_effects=[ls, n], label='v')
axs[0, 0].legend()
axs[0, 1].eventplot([[1, 2, 4], [2, 3]], colors=['b', 'g'], path_effects=[ws])
axs[0, 2].broken_barh([(0, 1), (2, 2)], (0, 1), path_effects=[sg, n])
axs[1, 0].hexbin([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], gridsize=4, path_effects=[sg, n])
axs[1, 1].quiver([0, 1], [0, 1], [1, 1], [1, 0], path_effects=[sg, n])
axs[1, 2].barbs([0, 1], [0, 1], [10, 40], [20, 60], path_effects=[ws])
axs[2, 0].pcolor([[1, 2], [3, 4]], edgecolors='k', path_effects=[ws])
axs[2, 1].tripcolor([0, 1, 0, 1], [0, 0, 1, 1], [1, 2, 3, 4], path_effects=[ws])
axs[2, 2].pcolormesh([[1, 2], [3, 4]], path_effects=[ws])
axs[2, 2].fill_betweenx([0, 1, 2], [0, 1, 1], path_effects=[sg])

if __name__ == "__main__":
    plt.show()
