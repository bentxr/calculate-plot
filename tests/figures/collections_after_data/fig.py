# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(7.0, 5.0))
axs[0, 0].hlines([-0.78, 1000.0, 0.0], -0.6, 6.8)
axs[0, 0].streamplot([0.0, 1.0, 2.0, 3.0], [0.0, 0.5, 1.0], np.array([[1.0, 1.0, 0.5, 1.0], [1.0, -0.3, 1.0, 1.0], [0.5, 1.0, 1.0, -1.0]], dtype=np.float64), np.array([[-1.0, 0.5, -0.2, 0.3], [0.4, -0.6, 1.0, 0.2], [-1.0, 0.6, 0.8, 0.1]], dtype=np.float64))
axs[0, 1].broken_barh([(-0.4, 3), (4.7, 2.4)], (2, 1.5), facecolors='none')
axs[0, 1].broken_barh([(1, 3)], (4, 1), facecolor='None')
axs[1, 0].quiver([3, 1.4, 5, 2], [5, 0.2, 0.5, 0], [-2, -1, 0.9, -4], [4, -2.8, 1.6, 3])
axs[1, 0].set_yscale('logit')
axs[1, 0].scatter([datetime.datetime(1975, 6, 1, 0, 0), datetime.datetime(1976, 7, 5, 0, 0)], [0.2, 0.7])
axs[1, 1].set_yscale('logit')
axs[1, 1].set_yticks([-10, 0, 1])

if __name__ == "__main__":
    plt.show()
