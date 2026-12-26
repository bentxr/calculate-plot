# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mcoll.CircleCollection([2000000.0], fc='C1', alpha=0.3, offsets=[[1, 1]], offset_transform=axs[0].transData)
axs[0].add_collection(p)
big = axs[0].scatter([1, 2], [1, 2], s=[300000.0], alpha=0.2, edgecolors='none')
cu = mpath.Path([[0, 0], [1, 2], [2, 0]], [1, 3, 3])
one = mcoll.PathCollection([cu], fc='C2', ec='k')
axs[1].add_collection(one)
axs[1].set(xlim=(0.9, 1.1), ylim=(0, 0.2))

if __name__ == "__main__":
    plt.show()
