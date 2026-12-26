# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(12, 4))
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], label='a')
axs[0].legend(loc='upper left', bbox_to_anchor=(0, 1), bbox_transform=fig.transFigure)
axs[1].plot([0, 10], [0, 10])
n = axs[1].inset_axes([2, 6, 3, 3], transform=axs[1].transData)
n.plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[2].plot([0, 10], [0, 10])
axs[2].secondary_xaxis(3, transform=axs[2].transData)
axs[2].indicate_inset([0.1, 0.5, 0.3, 0.3], transform=axs[2].transAxes)

if __name__ == "__main__":
    plt.show()
