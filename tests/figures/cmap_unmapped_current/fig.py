# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
plt.sca(axs[0])
plt.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.scatter([1, 2], [0, 1])
plt.prism()
plt.colorbar()
plt.sca(axs[1])
plt.streamplot([0, 1, 2, 3], [0, 1, 2], np.array([[1, 1, 1, 1], [1, 2, 1, 1], [1, 1, 1, 1]], dtype=np.float64), np.array([[0, 1, 0, 1], [1, 0, 1, 0], [0, 0, 1, 1]], dtype=np.float64), color=np.array([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], dtype=np.float64))
plt.summer()
plt.clim(0, 9)

if __name__ == "__main__":
    plt.show()
