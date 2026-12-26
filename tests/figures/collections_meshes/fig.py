# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.tri as mtri
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
p = mcoll.QuadMesh(np.array([[[0.0, 0.0], [1.0, 0.0], [2.0, 0.0], [3.0, 0.0]], [[0.2, 1.0], [1.2, 1.0], [2.2, 1.0], [3.2, 1.0]], [[0.4, 2.0], [1.4, 2.0], [2.4, 2.0], [3.4, 2.0]]], dtype=np.float64), array=[[1, 2, 3], [4, 5, 6]], cmap='viridis')
axs[0].add_collection(p)
fig.colorbar(p, ax=axs[0])
g = mcoll.QuadMesh(np.array([[[0.0, 0.0], [1.0, 0.0], [2.0, 0.0], [3.0, 0.0]], [[0.2, 1.0], [1.2, 1.0], [2.2, 1.0], [3.2, 1.0]], [[0.4, 2.0], [1.4, 2.0], [2.4, 2.0], [3.4, 2.0]]], dtype=np.float64), shading='gouraud', array=[[1, 2, 3, 4], [4, 5, 6, 7], [7, 8, 9, 0]], antialiased=False)
axs[1].add_collection(g)
t = mtri.Triangulation([0, 1, 2, 1], [0, 1, 0, 2])
tm = mcoll.TriMesh(t, array=[1, 2, 3, 4], cmap='plasma')
axs[2].add_collection(tm)
axs[2].set(xlim=(0, 2), ylim=(0, 2))

if __name__ == "__main__":
    plt.show()
