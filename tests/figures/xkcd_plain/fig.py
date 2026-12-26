# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.xkcd(0, length=0, randomness=3)
fig, axs = plt.subplots(1, 2, figsize=(9, 4))
axs[0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], 's-', ms=9)
axs[0].imshow([[1, 2], [3, 4]], extent=(0, 5, 0, 6))
axs[1].contour([[0, 1, 2], [1, 3, 4], [2, 4, 6]])
axs[1].quiver([0, 1], [0, 1], [1, 1], [1, 0])
axs[1].table([['1', '2']], loc='bottom')
axs[1].axvspan(0.5, 1, alpha=0.4)
axs[1].tick_params(which='both', labelsize=9)

if __name__ == "__main__":
    plt.show()
