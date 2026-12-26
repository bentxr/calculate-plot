# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].pcolormesh([[1, 2, 3], [2, 4, 7], [1, 5, 9]], rasterized=True)
axs[0, 1].pcolormesh([[1, 2, 3], [2, 4, 6], [1, 5, 9]], rasterized=False)
axs[1, 0].pcolor([[1, 2, 3], [2, 4, 6], [1, 5, 9]], rasterized=True)
axs[0, 0].plot([0, 3], [0, 3], 'r')
axs[1, 1].pcolormesh([[1, 2, 3], [2, 4, 6], [1, 5, 9]], shading='gouraud', rasterized=True, alpha=0.6)

if __name__ == "__main__":
    plt.show()
