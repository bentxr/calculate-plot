# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(5, 4))
p = mcoll.LineCollection([[[0, 0], [1, 1], [2, 0]], [[0, 1], [1, 2]], [[0, 2], [2, 3], [3, 0.5]]], colors='r', label='lines')
axs.add_collection(p)
a = mcoll.PolyCollection([[[0, 0], [1, 0], [0.5, 1]], [[1, 1], [2, 1], [2, 2], [1, 2]], [[2, 0], [3, 0], [3, 0.5]]], fc='g', label='polys')
axs.add_collection(a)
b = mcoll.RegularPolyCollection(5, sizes=[100], label='regular', fc='C3', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs.transData)
axs.add_collection(b)
ci = mcoll.CircleCollection([80, 20, 200], label='circles', fc='C4', ec='k', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs.transData)
axs.add_collection(ci)
x = mpatches.Circle((1, 3), 0.2)
d = mcoll.PatchCollection([x], label='patches', fc='C5', ec='k')
axs.add_collection(d)
e = mcoll.StarPolygonCollection(5, sizes=[100], rotation=0.5, label='stars', lw=0.5, ec='r', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs.transData)
axs.add_collection(e)
axs.legend(loc='upper right', scatterpoints=3)
axs.set(xlim=(0, 7))

if __name__ == "__main__":
    plt.show()
