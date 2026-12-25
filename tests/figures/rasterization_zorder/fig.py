# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
axs[0].plot([0, 1, 2], [1, 3, 2])
axs[1].plot([0, 1, 2], [1, 3, 2])
axs[2].plot([0, 1, 2], [1, 3, 2])
axs[0].fill_between([0, 1, 2], [1, 2, 1], zorder=-3)
axs[0].scatter([0, 1], [1, 2], zorder=-1)
axs[0].set_rasterization_zorder(0)
axs[1].set_rasterization_zorder(2)
axs[1].grid(True)
axs[2].set_rasterization_zorder(10)
axs[2].set_title('all')

if __name__ == "__main__":
    plt.show()
