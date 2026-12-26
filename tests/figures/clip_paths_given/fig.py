# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(8, 6))
i = axs[0, 0].imshow([[1, 2], [3, 4]])
c = mpatches.Circle((0, 0), radius=1, transform=axs[0, 0].transData)
i.set_clip_path(c)
i.changed()
j = axs[0, 1].imshow([[1, 2], [3, 4]], extent=(0, 5, 0, 5))
r = mpatches.Rectangle((1, 1), 2, 2, transform=axs[0, 1].transData)
j.set_clip_path(r)
p = mpath.Path([[0, 0], [1, 0], [0.5, 1], [0, 0]])
l = axs[0, 2].plot([0, 1, 2], [0, 3, 1], lw=9)
l[0].set_clip_path(p, axs[0, 2].transAxes)
q = mpatches.Rectangle((-5, -5), 10, 10, facecolor='g')
q.set_clip_path(p, transform=axs[1, 0].transAxes)
axs[1, 0].add_patch(q)
k = mcoll.LineCollection([[[0, 0], [1, 1]], [[0, 1], [1, 0]]], linewidths=9)
k.set_clip_path((p, axs[1, 1].transAxes))
axs[1, 1].add_collection(k)
s = axs[1, 2].scatter([1, 2, 3], [1, 2, 3], s=900)
o = mpatches.Circle((0.5, 0.5), 0.3, transform=axs[1, 2].transAxes)
s.set(clip_path=o)
n = axs[1, 2].plot([1, 2, 3], [3, 1, 2], lw=5)
n[0].set_clip_path(None)

if __name__ == "__main__":
    plt.show()
