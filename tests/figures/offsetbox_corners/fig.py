# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
t = offsetbox.TextArea('fig')
b = offsetbox.AnnotationBbox(t, (0.5, 0.5), xybox=(20, 30), xycoords='figure fraction', boxcoords='offset pixels', arrowprops={'arrowstyle': '->'})
fig.add_artist(b)
t2 = offsetbox.TextArea('e')
b2 = offsetbox.AnnotationBbox(t2, (0.5, 0.5), arrowprops={'relpos': (0, 0)})
axs[0].add_artist(b2)
t3 = offsetbox.TextArea('n')
b3 = offsetbox.AnnotationBbox(t3, (0.2, 0.2), xybox=(0.7, 0.8), arrowprops={'arrowstyle': '->', 'patchA': None, 'shrinkA': 0}, bboxprops={'boxstyle': 'round', 'fc': 'none', 'lw': 2, 'mutation_aspect': 2}, gid='g')
axs[0].add_artist(b3)
b3.arrow_patch.set_color('r')
h1 = offsetbox.TextArea('in')
h2 = offsetbox.TextArea('hidden')
h2.set_visible(False)
h3 = offsetbox.DrawingArea(20, 10)
h4 = mcoll.CircleCollection([60, 20], offsets=[(5, 5), (15, 5)], facecolors='g')
h = offsetbox.HPacker(children=[h1, h2, h3], mode='expand', align='center')
w = mpatches.Wedge((10, 5), 5, 30, 300)
h3.add_artist(w)
v = offsetbox.VPacker(width=150, children=[h, t3])
va = offsetbox.AnchoredOffsetbox('upper right', child=v, prop={'size': 'small', 'family': 'serif'})
axs[1].add_artist(va)
axs[1].set_ylim(1, 100)
axs[1].set_yscale('log')
x = offsetbox.AuxTransformBox(axs[1].transData)
xr = mpatches.Rectangle((0.1, 2), 0.3, 20)
x.add_artist(xr)
xa = offsetbox.AnchoredOffsetbox('lower left', child=x)
axs[1].add_artist(xa)
ro = offsetbox.TextArea('rot', textprops={'rotation': 30, 'ha': 'right'})
rb = offsetbox.AnnotationBbox(ro, (0.8, 5))
axs[1].add_artist(rb)

if __name__ == "__main__":
    plt.show()
