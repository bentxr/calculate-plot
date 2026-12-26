# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 6))
axs[0].scatter([[0, 1, 2], [0, 1, 2]], [[0, 0, 0], [1, 1, 1]], c=[[0, 1, 2], [1, 2, 3]], s=200, edgecolors='face')
axs[1].scatter(np.array([[0.0, 1.0], [2.0, 3.0]], dtype=np.float64), [0, 1, 2, 3], c=[1, 2, 3, 4], s=[[10, 40], [90, 160]])
axs[1].scatter(2, 1, marker='s')

if __name__ == "__main__":
    plt.show()
