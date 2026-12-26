# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 6))
axs[0].plot([1, 2, 3], [1, 3, 2], marker=[[-1, -1], [1, -1], [1, 1], [0, 0.2], [-1, 1], [-1, -1]], ms=20, mec='k', label='points')
axs[0].plot([1, 2, 3], [2, 1, 3], 'r:', marker=((0, 0), (3, 1), (1, 3)), ms=15, markevery=2, fillstyle='none')
axs[0].legend()
axs[1].scatter([1, 2, 3], [1, 2, 3], s=[100, 400, 900], marker=[[-1, -1], [1, -1], [1, 1], [0, 0.2], [-1, 1], [-1, -1]], c=[1, 2, 3], edgecolors='k')
l = axs[1].plot([1, 2, 3], [3, 2, 1])
l[0].set_marker([[0, 0], [2, 0], [0, 1]])
l[0].set_markersize(18)

if __name__ == "__main__":
    plt.show()
