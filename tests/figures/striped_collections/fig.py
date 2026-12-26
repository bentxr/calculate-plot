# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].vlines([1, 2, 3, 4, 5], 0, 1, linewidth=20, linestyle=[':', '-', '--'], gapcolor='orange', alpha=0.5)
axs[0, 1].vlines([1, 2, 3, 4, 5], 0, 1, linewidth=12, linestyle=[':', '-', '--'], gapcolor=['r', 'k'], alpha=0.5)
h = axs[1, 0].hlines([1, 2, 3], 0, 1, lw=8, ls='--', colors=['r', 'g'])
h.set_gapcolor('0.5')
h.set_alpha(0.4)
c = mcoll.LineCollection([[[0, 0], [1, 1]], [[0, 1], [1, 0]], [[0, 0.5], [1, 0.5]]], linewidths=6, linestyles=(0, (2, 1)), gapcolor=['y', 'c'])
axs[1, 1].add_collection(c)

if __name__ == "__main__":
    plt.show()
