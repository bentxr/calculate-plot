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
p = mcoll.LineCollection([[[0, 0], [1, 1], [2, 0]], [[0, 1], [1, 2]], [[0, 2], [2, 3], [3, 0.5]]], colors=['r', 'g', 'b'], linewidths=[1, 2, 4], linestyles=['-', '--', ':'])
axs[0].add_collection(p)
q = mcoll.LineCollection([[[0, 3], [3, 3]], [[0, 4], [3, 4]]], linestyle=(0, (5, 2, 1, 2)), color='k', lw=2, zorder=5, label='x')
axs[0].add_collection(q)
q.set_linestyle([(0, (3, 3)), '-.'])
cap = mcoll.LineCollection([[[0.5, 3.5], [2.5, 3.5]]], lw=8, capstyle='round', ec='C4')
axs[0].add_collection(cap)
join = mcoll.LineCollection([[[0, 5], [1, 6], [2, 5]]], lw=8, joinstyle='bevel', alpha=0.5)
axs[0].add_collection(join)
m = mcoll.LineCollection([[[0, 0], [1, 1], [2, 0]], [[0, 1], [1, 2]], [[0, 2], [2, 3], [3, 0.5]]], array=[1, 2, 3], cmap='plasma', lw=3)
axs[1].add_collection(m)
fig.colorbar(m, ax=axs[1])
m.set_clim(0, 4)
axs[0].legend()

if __name__ == "__main__":
    plt.show()
