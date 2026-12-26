# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].plot([1, 2, 3], marker=(5, 1), markersize=20)
axs[0].plot([2, 3, 4], marker=(6, 0, 20), markersize=18, ls='--')
axs[0].plot([3, 4, 5], marker=(7, 2, 45), markersize=22)
axs[0].plot([4, 5, 6], marker=[3, 0], ms=15, mfc='w', label='a triangle')
axs[0].plot([5, 6, 7], marker=(20, 1, 10.5), ms=16)
axs[0].legend()
axs[1].scatter([1, 2, 3], [1, 2, 3], s=[100, 300, 500], marker=(5, 1, 15), c=[1, 2, 3])
axs[1].scatter([1, 2, 3], [2, 3, 4], s=200, marker=(4, 0), ec='k')
axs[1].scatter([1, 2, 3], [3, 4, 5], s=300, marker=(8, 2))

if __name__ == "__main__":
    plt.show()
