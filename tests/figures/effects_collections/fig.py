# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(9, 7))
n = patheffects.Normal()
sp = patheffects.SimplePatchShadow((3, -3))
ws = patheffects.withStroke(linewidth=5, foreground='k')
s = patheffects.Stroke(linewidth=4, foreground='w', hatch=None)
axs[0, 0].scatter([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], s=80, path_effects=[sp, n], label='one')
axs[0, 0].scatter([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5], s=[20, 40, 60, 80, 100, 120], c=[0, 1, 2, 3, 4, 5], edgecolors=['r', 'k'], linewidths=[1, 2], path_effects=[ws])
axs[0, 0].legend()
axs[0, 1].fill_between([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], [0, 0, 1, 1, 2, 2], hatch='/', path_effects=[ws])
cs = axs[1, 0].contour([[0, 1, 2], [1, 3, 4], [2, 4, 6]])
cs.set_path_effects([ws])
lc = mcoll.LineCollection([[(0, 0), (1, 1), (2, 0)], [(0, 1), (2, 2)]], linestyles=['--', '-'], colors=['m', 'c'], path_effects=[sp, ws])
axs[1, 1].add_collection(lc)
axs[1, 1].autoscale()

if __name__ == "__main__":
    plt.show()
