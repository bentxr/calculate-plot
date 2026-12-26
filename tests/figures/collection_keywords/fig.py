# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].fill_between([0, 1, 2, 3], [1, 3, 2, 4], linestyle='--', edgecolor='k', linewidth=3, capstyle='round', joinstyle='round')
axs[0, 0].fill_betweenx([0, 1, 2, 3], [1, 3, 2, 4], hatch='x', hatchcolor='r', hatch_linewidth=3, ls=':', ec='b', clip_on=False)
axs[0, 1].scatter([0, 1, 2, 3], [1, 3, 2, 4], s=600, hatch='//', hatchcolor='g', hatch_linewidth=2, linestyle='--', edgecolor='k', linewidth=2, joinstyle='bevel')
axs[0, 1].scatter([0, 1, 2, 3], [2, 2, 2, 2], visible=False)
axs[0, 1].scatter([0, 3], [1, 1], s=900, clip_on=False, capstyle='round')
axs[0, 1].set_xlim(xmin=0, xmax=3)
axs[1, 0].hlines([1, 2], 0, [2, 3], linestyles='--', clip_on=False, edgecolor='r', linewidth=5)
axs[1, 0].vlines([1, 2], 0, 3, visible=False)
axs[1, 0].vlines([0.5], 0, 3, joinstyle='round', facecolor='b', hatch='x')
axs[1, 0].set_xlim(xmin=1)
axs[1, 0].set_ylim(ymax=2.5)

if __name__ == "__main__":
    plt.show()
