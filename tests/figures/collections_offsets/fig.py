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

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
p = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], offsets=[[0, 0], [5, 3]], fc=['r', 'g', 'b'])
axs[0].add_collection(p)
l = mcoll.LineCollection([[[0, 0], [1, 1], [2, 0]], [[0, 1], [1, 2]], [[0, 2], [2, 3], [3, 0.5]]], offsets=[10, 20])
axs[0].add_collection(l)
s = mcoll.PolyCollection([[[-5, -5], [5, -5], [0, 9]]], sizes=[1, 4, 9], closed=False, ec='k', lw=2, transform=axs[1].transAxes, offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(s)
s.set_sizes([4, 1], 100)
s.set_verts([[[-9, -9], [9, -9], [0, 9]]], False)
none = mcoll.EllipseCollection([10], [20], [30])
axs[1].add_collection(none)
t = mcoll.LineCollection([[[0, 0], [1, 1]]], transform=axs[2].transAxes, color='r')
axs[2].add_collection(t)
f = mcoll.FillBetweenPolyCollection('x', np.array([0.0, 1.0, 2.0], dtype=np.float64), np.array([1.0, 2.0, 1.0], dtype=np.float64), np.array([0.0], dtype=np.float64), fc='C4', interpolate=True)
axs[2].add_collection(f)
f.set_data(np.array([0.0, 1.0, 2.0, 3.0], dtype=np.float64), np.array([1.0, 2.0, 1.0, 4.0], dtype=np.float64), np.array([0.5, 0.5, 2.0, 0.5], dtype=np.float64), where=[True, True, True, False])
axs[2].relim()
axs[2].autoscale_view()

if __name__ == "__main__":
    plt.show()
