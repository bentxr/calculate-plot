# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
plt.sca(axs[0])
plt.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.colorbar()
plt.inferno()
plt.clim(1, 4)
plt.sca(axs[1])
plt.contour([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.colorbar()
plt.hot()
plt.clim(0, 8)
plt.sca(axs[2])
plt.contourf([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], extend='both')
plt.colorbar(orientation='horizontal')
plt.winter()
plt.clim(2, 5)

if __name__ == "__main__":
    plt.show()
