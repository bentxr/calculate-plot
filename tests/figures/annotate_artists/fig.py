# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox
import matplotlib.patches as mpatches
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 2, figsize=(9, 4))
ls = a[0].plot([0, 1], [0, 1])
t1 = a[0].annotate('first', (0.2, 0.8), bbox={'boxstyle': 'round', 'fc': 'w'})
t2 = a[0].annotate('right of it', (1, 0.5), xycoords=t1, xytext=(30, 0), textcoords='offset points', va='center', arrowprops={'arrowstyle': '->'})
a[0].annotate('above', (0, 1), xycoords=t2, va='bottom', color='r')
a[0].annotate('mixed', (0.5, -20), xycoords=(t1, 'axes points'), annotation_clip=False)
p = mpatches.Circle((0.7, 0.3), 0.1)
a[0].add_patch(p)
a[0].annotate('patch', (0.5, 0.5), xycoords=p, ha='center')
a[0].annotate('line', (0.5, 1), xycoords=ls[0])
sc = a[0].scatter([0.1, 0.3], [0.4, 0.5])
a[0].annotate('points', (1, 0), xycoords=sc, color='g')
a[1].annotate('other axes', (0.9, 0.1), xycoords=a[0], color='b', annotation_clip=False)
a[1].annotate('figure', (0.5, 0.95), xycoords=fig)
a[1].annotate('by data', (0.2, 0.5), xycoords=a[1].transData, xytext=(0.6, 0.7), textcoords=a[1].transAxes, arrowprops={'arrowstyle': '-|>', 'connectionstyle': 'arc3,rad=0.3'})
tr = mtransforms.Affine2D()
tr.translate(10, 20)
a[1].annotate('sum', (0.5, 0.5), xycoords=a[1].transData + tr)
a[1].annotate('polar', (0.9, 0.8), xycoords='polar', xytext=(0.5, 0.4), textcoords='polar', arrowprops={'arrowstyle': '->'})
g = a[1].legend([], [], title='legend', loc='lower right')
a[1].annotate('on the legend', (0, 1), xycoords=g)
ta = offsetbox.TextArea('box')
ab = offsetbox.AnnotationBbox(ta, (1, 1), xycoords=t1, boxcoords=('offset points', a[0].transAxes), xybox=(20, 0.95), arrowprops={'arrowstyle': '->'})
a[0].add_artist(ab)

if __name__ == "__main__":
    plt.show()
