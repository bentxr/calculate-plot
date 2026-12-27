# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 1, sharey='col')
axs[0].plot([1, 2, 3], [2, 5, 6.9])
axs[0].margins(0)
cs1 = axs[1].contour([[0.0, 0.7833, 0.9738, 0.4274], [0.0, 0.5991, 0.7448, 0.3269], [0.2, 0.1, 0.4, 0.9]])
axs[1].clabel(cs1)

if __name__ == "__main__":
    plt.show()
