# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mcoll.RegularPolyCollection(5, sizes=[100, 300], rotation=0.3, facecolors=['r', 'g'], edgecolors='k', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0].transData)
axs[0].add_collection(p)
p.set_offsets([[1.5, 1.5], [3.5, 1.5]])
p.set_sizes([200])
st = mcoll.StarPolygonCollection(5, sizes=[400], fc='C1', alpha=0.5, offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[0].transData)
axs[0].add_collection(st)
st2 = mcoll.AsteriskPolygonCollection(6, sizes=[300], lw=2, ec='C2', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(st2)
ci = mcoll.CircleCollection([50, 150, 450], array=[1, 2, 3, 4], cmap='magma', offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(ci)
fig.colorbar(ci, ax=axs[1])
one = mcoll.RegularPolyCollection(3, offsets=[[1, 1], [2, 2], [3, 1], [4, 2]], offset_transform=axs[1].transData)
axs[1].add_collection(one)

if __name__ == "__main__":
    plt.show()
