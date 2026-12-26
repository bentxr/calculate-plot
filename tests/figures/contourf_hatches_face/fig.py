# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 7))
cs0 = axs[0, 0].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['/', 'o'])
cs0.set_edgecolor('face')
cs0.set_cmap('magma')
cs1 = axs[0, 1].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['/', 'o'])
cs1.set_edgecolor('face')
cs1.set_alpha(0.5)
cs2 = axs[1, 0].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['/', 'o'])
cs2.set_edgecolor('face')
cs2.set_clim(-2, 9)
cs3 = axs[1, 1].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['/', 'o'])
cs3.set_edgecolor('face')
cs3.set_facecolor('r')

if __name__ == "__main__":
    plt.show()
