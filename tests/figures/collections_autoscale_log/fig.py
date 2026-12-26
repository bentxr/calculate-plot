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
axs[0].set_xscale('log')
axs[0].set_yscale('log')
p = mcoll.PolyCollection([[[1, 1], [10, 1], [100, 1000]], [[0, 1], [5, 5], [2, 50]]], fc='C1')
axs[0].add_collection(p)
l = mcoll.LineCollection([[[2, 3], [2000, 3]]])
axs[0].add_collection(l)
axs[1].set_yscale('log')
k = mcoll.CircleCollection([100], offsets=[[1, 1], [2, 100], [3, 0]], offset_transform=axs[1].transData)
axs[1].add_collection(k)
na = mcoll.LineCollection([[[0, 1], [50, 100000.0]]])
axs[1].add_collection(na, autolim=False)
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
