# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(6, 5))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 1].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].set_rasterized(True)
axs[0, 1].set_rasterized(True)
axs[1, 0].set_facecolor('0.9')
axs[1, 1].set(rasterized=True)

if __name__ == "__main__":
    plt.show()
