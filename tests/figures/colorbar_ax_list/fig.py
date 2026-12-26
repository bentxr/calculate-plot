# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2)
im = axs[0, 0].imshow([[0, 1], [2, 3]])
fig.colorbar(im, ax=[axs[0, 0], axs[0, 1]])
fig.colorbar(im, ax=[axs[0, 0]], location='bottom', shrink=0.6)
fig.colorbar(im, ax=[axs[1, 0]], location='left')
fig.colorbar(im, ax=axs[1, 1], location='left')
fig.subplots_adjust(left=0.2, right=0.95)

if __name__ == "__main__":
    plt.show()
