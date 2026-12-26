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

fig, ax = plt.subplots(figsize=(6, 5))
ax.plot([0, 1], [0, 1])
a = offsetbox.AnchoredText('before', 'upper left')
ax.add_artist(a)
a.set(zorder=1, gid='an id')
a.txt.set_text('after')
a.patch.set_facecolor('y')
d = offsetbox.DrawingArea(30, 20)
q = mpatches.Rectangle((2, 2), 20, 10)
d.add_artist(q)
q.set_facecolor('r')
t = offsetbox.TextArea('t')
t.set_text('text')
t.set_multilinebaseline(True)
v = offsetbox.VPacker(children=[t, d])
v.set_width(80)
b = offsetbox.AnnotationBbox(v, (0.6, 0.4))
b.set_fontsize(20)
b.patch.set_linewidth(3)
ax.add_artist(b)
h = offsetbox.AnnotationBbox(t, (0.1, 0.1), visible=False)
ax.add_artist(h)
i = offsetbox.OffsetImage([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 11]])
i.set_zoom(5)
i.set_data([[3, 2], [1, 0]])
j = offsetbox.AnnotationBbox(i, (0.8, 0.8))
ax.add_artist(j)
g = offsetbox.AnchoredText('gone', 'center')
ax.add_artist(g)
g.remove()
m = offsetbox.AnchoredText('moved', 'lower left')
ax.add_artist(m)
m.set_bbox_to_anchor((0.5, 0.0), ax.transAxes)

if __name__ == "__main__":
    plt.show()
