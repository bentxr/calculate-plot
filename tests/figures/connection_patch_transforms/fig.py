# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
a = mpatches.ConnectionPatch(xyA=(0.2, 0.3), coordsA=axs[0].transData, xyB=(0.7, 0.8), coordsB=axs[1].transAxes, arrowstyle='->')
fig.add_artist(a)
b = mpatches.ConnectionPatch((0.1, 0.1), (0.9, 0.5), fig.transFigure, color='r')
fig.add_artist(b)

if __name__ == "__main__":
    plt.show()
