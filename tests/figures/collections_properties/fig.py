# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
p = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], facecolors='none', edgecolors=['r', 'b'], hatch='x', hatchcolors=['g', 'k', 'r'], urls=['a', 'b', None], gid='g', snap=True)
axs[0].add_collection(p)
q = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], offsets=[[0, 20]], norm='log', clim=(1, 5), array=[1, 2, 3], clip_on=False)
axs[0].add_collection(q)
n = mcoll.LineCollection([[[0, 0], [1, float('nan')], [2, 2], [3, 1]]])
axs[1].add_collection(n)
none = mcoll.LineCollection([])
axs[1].add_collection(none)
none.set_segments([[[0, 0], [1, 1], [2, 0]], [[0, 1], [1, 2]], [[0, 2], [2, 3], [3, 0.5]]])
axs[1].relim()
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
