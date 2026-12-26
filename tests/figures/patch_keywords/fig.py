# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].bar([0, 1, 2, 3], [1, 3, 2, 4], hatch='/', hatch_linewidth=4, joinstyle='round', lw=4, ec='k', clip_on=False)
axs[0, 0].barh([0, 1, 2, 3], [1, 1, 1, 1], visible=False)
axs[0, 1].hist([1, 2, 2, 3, 3, 3], hatch='x', hatch_linewidth=2, ec='w', capstyle='round', joinstyle='bevel')
axs[0, 1].hist([1, 2, 2, 3, 3, 3], histtype='step', ls='--', lw=3, joinstyle='round')
axs[1, 0].fill([0, 1, 2], [0, 2, 0], ls='--', lw=5, ec='r', capstyle='round', joinstyle='round')
axs[1, 0].fill([0, 1, 2], [3, 2, 3], visible=False)
axs[1, 1].axhspan(1, 2, hatch='o', hatch_linewidth=3, ec='k', clip_on=False)
axs[1, 1].axvspan(0.2, 0.4, visible=False)
axs[1, 1].axvspan(0.5, 0.7, joinstyle='round', lw=6, ec='g')

if __name__ == "__main__":
    plt.show()
