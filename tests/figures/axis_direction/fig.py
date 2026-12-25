# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].invert_xaxis()
axs[0, 0].plot([3, 5], [0, 6])
axs[0, 0].invert_yaxis()
axs[0, 1].plot([1, 10, 100], [1, 3, 2])
axs[0, 1].set_xscale('log')
axs[0, 1].set_xinverted(True)
axs[0, 1].set_yinverted(False)
axs[0, 1].set_xbound(2, 50)
axs[0, 2].plot([0, 1, 2], [1, 3, 2])
axs[0, 2].set_xlim(3, -1)
axs[0, 2].set_xbound((0, 2))
axs[0, 2].set_ybound(upper=5)
axs[0, 2].plot([8], [9], 'o')
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].set_yinverted(True)
axs[1, 0].invert_yaxis()
axs[1, 0].invert_xaxis()
axs[1, 0].set_ybound(0, None)
axs[1, 1].imshow([[1, 2], [3, 4]])
axs[1, 1].invert_yaxis()
axs[1, 2].bar([1, 2, 3], [3, 1, 2])
axs[1, 2].set_xlim(0, 6)
axs[1, 2].set_xinverted(True)
axs[1, 2].set_ybound(lower=0.5)

if __name__ == "__main__":
    plt.show()
