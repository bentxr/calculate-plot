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

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], facecolors=['r', 'g', 'b'], edgecolors='k', linewidths=2)
axs[0].add_collection(p)
o = mcoll.PolyCollection([[[0, 2], [1, 3], [1, 2]]], closed=False, facecolor='none', edgecolor='C1', hatch='/')
axs[0].add_collection(o)
m = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], array=[1, 2, 3], cmap='viridis', edgecolors='face')
axs[1].add_collection(m)
m.set_verts([[[0, 0], [2, 0], [1, 2]], [[2, 2], [3, 2], [3, 3]], [[0, 2], [1, 3], [0, 3]]])
m.set_array([3, 2, 1])
fig.colorbar(m, ax=axs[1])
fb = mcoll.FillBetweenPolyCollection('x', np.array([0.0, 1.0, 2.0, 3.0], dtype=np.float64), np.array([4.0, 5.0, 4.0, 5.0], dtype=np.float64), np.array([3.0, 3.0, 3.5, 3.0], dtype=np.float64), color='C5')
axs[1].add_collection(fb)
fy = mcoll.FillBetweenPolyCollection('y', np.array([0.0, 1.0, 2.0], dtype=np.float64), np.array([4.0, 5.0, 4.0], dtype=np.float64), np.array([3.0, 3.0, 3.5], dtype=np.float64), where=[True, True, False], step='mid')
axs[1].add_collection(fy)

if __name__ == "__main__":
    plt.show()
