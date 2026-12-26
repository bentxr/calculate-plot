# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(11, 4))
d1 = offsetbox.DrawingArea(60, 40, 0, 0, clip=True)
k1 = mpatches.Circle((0, 0), 25, fc='r')
d1.add_artist(k1)
k2 = mpatches.Rectangle((20, 10), 60, 15, ec='b')
d1.add_artist(k2)
pb = offsetbox.PaddedBox(d1, 5, draw_frame=True, patch_attrs={'facecolor': 'lightyellow', 'linestyle': '--'})
a1 = offsetbox.AnchoredOffsetbox('upper left', child=pb, frameon=False)
axs[0].add_artist(a1)
d2 = offsetbox.DrawingArea(60, 40, 10, 5)
k3 = mpatches.Circle((0, 0), 25, fc='g')
d2.add_artist(k3)
pb2 = offsetbox.PaddedBox(d2, pad=3)
a2 = offsetbox.AnchoredOffsetbox('lower right', child=pb2, prop={'size': 20})
axs[0].add_artist(a2)
axs[1].set_xlim(0, 10)
axs[1].set_ylim(0, 5)
aux = offsetbox.AuxTransformBox(axs[1].transData)
el = mpatches.Ellipse((0, 0), 2, 1, angle=30, fc='m')
aux.add_artist(el)
a3 = offsetbox.AnchoredOffsetbox('upper left', child=aux, pad=0.5, borderpad=0.4, frameon=True)
axs[1].add_artist(a3)
bar = offsetbox.AuxTransformBox(axs[1].transData)
ba = mpatches.Rectangle((0, 0), 3, 0, fc='none', ec='k')
bar.add_artist(ba)
un = offsetbox.TextArea('3 units')
sb = offsetbox.VPacker(children=[bar, un], align='center', pad=0, sep=5)
a4 = offsetbox.AnchoredOffsetbox('lower center', child=sb, frameon=False)
axs[1].add_artist(a4)
m1 = offsetbox.TextArea('first\nsecond line', multilinebaseline=True, textprops={'size': 9})
m2 = offsetbox.TextArea('base g')
mh = offsetbox.HPacker(children=[m1, m2], sep=6)
a5 = offsetbox.AnchoredOffsetbox('center', child=mh)
axs[2].add_artist(a5)

if __name__ == "__main__":
    plt.show()
