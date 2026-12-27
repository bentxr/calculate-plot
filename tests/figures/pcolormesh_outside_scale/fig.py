# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2)
axs[0, 0].set_xscale('logit')
axs[0, 0].pcolormesh([-0.5, 0.1, 0.6, 1.4], [0, 1, 2], [[1, 2, 3], [4, 5, 6]], edgecolors='k')
axs[0, 1].set_yscale('log', nonpositive='mask')
axs[0, 1].pcolormesh([0, 1, 2, 3], [-1, 0.1, 10], [[1, 2, 3], [4, 5, 6]])
axs[1, 0].set_xscale('logit')
axs[1, 0].set_yscale('log', nonpositive='mask', base=3)
axs[1, 0].pcolormesh([-0.5, 0.1, 0.6, 1.4], [-1, 0.1, 10], [[1, 2, 3], [4, 5, 6]])
axs[1, 1].set_xscale('logit', nonpositive='clip')
axs[1, 1].pcolormesh([-0.5, 0.1, 0.6, 1.4], [0, 1, 2], [[1, 2, 3], [4, 5, 6]])

if __name__ == "__main__":
    plt.show()
