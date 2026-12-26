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

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
a = mpatches.Circle((0.5, 0.5), 0.3, fc='r', ec='k', lw=2)
b = mpatches.Rectangle((1, 1), 1, 0.5, angle=20, fill=False, ls='--')
d = mpatches.Wedge((2.5, 0.5), 0.4, 30, 300, fc='b', aa=False)
e = mpatches.Polygon([[0, 2], [1, 2], [0.5, 3]])
p = mcoll.PatchCollection([a, b, d, e], match_original=True)
axs[0].add_collection(p)
m = mcoll.PatchCollection([a, b, d, e], alpha=0.4, cmap='jet')
axs[1].add_collection(m)
m.set_array([10, 20, 30, 40])
fig.colorbar(m, ax=axs[1])
a.set_radius(0.1)
late = mcoll.PatchCollection([a], facecolor='C2')
axs[0].add_collection(late)
axs[0].autoscale_view()
axs[1].autoscale_view()

if __name__ == "__main__":
    plt.show()
