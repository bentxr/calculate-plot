# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'savefig.bbox': 'tight',
})
fig = plt.figure(figsize=(6, 5))
axs = fig.subplots(2, 2)
i = axs[0, 0].imshow([[1, 2], [3, 4]])
c = mpatches.Circle((1.6, 0.5), 0.8, transform=axs[0, 0].transData)
i.set_clip_path(c)
axs[0, 0].set_xlim(0, 1)
l = axs[0, 1].plot([0, 2, 4], [0, 3, 1])
axs[0, 1].set_xlim(1, 3)
r = mpatches.Rectangle((-0.3, 0.2), 1.6, 0.5, transform=axs[0, 1].transAxes)
l[0].set_clip_path(r)
s = axs[1, 0].scatter([0, 1, 2], [0, 1, 2], s=300)
axs[1, 0].set_xlim(0.5, 1.5)
p = mpatches.RegularPolygon((0.9, 0.5), 5, radius=0.4, transform=axs[1, 0].transAxes)
s.set_clip_path(p)
x = axs[1, 1].text(0.8, 0.5, 'a long text over the edge', transform=axs[1, 1].transAxes, clip_on=True)
d = mpatches.Circle((1, 0.5), 0.3, transform=axs[1, 1].transAxes)
x.set_clip_path(d)
q = mpatches.Rectangle((0.8, 0.1), 0.6, 0.2, transform=axs[1, 1].transAxes)
axs[1, 1].add_artist(q)
z = mpatches.Wedge((1, 0), 0.4, 0, 120, transform=axs[1, 1].transAxes)
q.set_clip_path(z)

if __name__ == "__main__":
    plt.show()
