# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
l = axs[0, 0].plot([1, 2, 3], [[1, 2], [3, 1], [2, 4]], label=['one', 'two'])
axs[0, 0].legend()
l[1].set_linewidth(5)
axs[0, 1].plot([[1, 2, 5], [2, 3, 1], [4, 1, 2], [3, 3, 3]], 'o--', label='all')
axs[0, 1].plot([1, 2], [2, 2])
axs[0, 1].legend()
axs[1, 0].plot(np.array([[0.0, 1.0], [1.0, 2.0]], dtype=np.float64), np.array([[0.0, 3.0], [2.0, 1.0]], dtype=np.float64), color='g')
axs[1, 0].plot([[0], [1]], [[1, 2, 3], [2, 1, 0]], ':')
axs[1, 1].plot(1, 2, 'o', ms=30)
axs[1, 1].plot([2], 3, 'xr', ms=20)
axs[1, 1].plot(4, 's', label=['single'])
axs[1, 1].legend()

if __name__ == "__main__":
    plt.show()
