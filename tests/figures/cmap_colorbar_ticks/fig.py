# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
plt.sca(axs[0])
plt.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], norm='log', vmin=1, vmax=6)
plt.colorbar(extend='both', label='log')
plt.clim(0.1, 100)
plt.sca(axs[1])
plt.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.colorbar(ticks=[1, 3, 5], format='%.2f', drawedges=False)
plt.clim(0, 10)
plt.bone()

if __name__ == "__main__":
    plt.show()
