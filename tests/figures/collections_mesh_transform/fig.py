# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 3))
p = mcoll.QuadMesh(np.array([[[0.1, 0.1], [0.9, 0.1]], [[0.1, 0.9], [0.9, 0.9]]], dtype=np.float64), facecolors=['C1'], transform=axs[0].transAxes)
axs[0].add_collection(p)
axs[1].set_yscale('log')
g = mcoll.QuadMesh(np.array([[[1.0, 1.0], [2.0, 1.0]], [[1.0, 100.0], [2.0, 100.0]]], dtype=np.float64), facecolors=['C2'], edgecolors='k', lw=2)
axs[1].add_collection(g)

if __name__ == "__main__":
    plt.show()
