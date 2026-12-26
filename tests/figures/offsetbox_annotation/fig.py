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

fig, ax = plt.subplots(figsize=(7, 6))
ax.set_xlim(0, 1)
ax.set_ylim(0, 1)
t = offsetbox.TextArea('Test 1')
b1 = offsetbox.AnnotationBbox(t, (0.5, 0.7), xybox=(-20, 40), xycoords='data', boxcoords='offset points', arrowprops={'arrowstyle': '->'}, bboxprops={'boxstyle': 'sawtooth,pad=0.5'})
ax.add_artist(b1)
t2 = offsetbox.TextArea('Test 2')
b2 = offsetbox.AnnotationBbox(t2, (0.5, 0.7), xybox=(1.02, 0.7), xycoords='data', boxcoords=('axes fraction', 'data'), box_alignment=(0.0, 0.5), arrowprops={'arrowstyle': '-|>', 'relpos': (0, 0.2), 'connectionstyle': 'arc3,rad=0.3', 'mutation_scale': 20})
ax.add_artist(b2)
da = offsetbox.DrawingArea(20, 20, 0, 0)
p = mpatches.Circle((10, 10), 10)
da.add_artist(p)
b3 = offsetbox.AnnotationBbox(da, (0.3, 0.55), xybox=(0.1, 0.2), frameon=False, arrowprops={'facecolor': 'r'})
ax.add_artist(b3)
t4 = offsetbox.TextArea('big', textprops={'size': 20, 'color': 'g'})
b4 = offsetbox.AnnotationBbox(t4, (0.8, 0.2), pad=1.0, fontsize=14, box_alignment=(1.0, 0.0))
ax.add_artist(b4)
t5 = offsetbox.TextArea('out')
b5 = offsetbox.AnnotationBbox(t5, (1.5, 0.2), xybox=(0.2, 0.9))
ax.add_artist(b5)
t6 = offsetbox.TextArea('shown')
b6 = offsetbox.AnnotationBbox(t6, (1.5, 0.2), xybox=(0.2, 0.9), annotation_clip=False)
ax.add_artist(b6)
t7 = offsetbox.TextArea('hidden')
b7 = offsetbox.AnnotationBbox(t7, (1.5, 0.5), xycoords='axes fraction', annotation_clip=True)
ax.add_artist(b7)

if __name__ == "__main__":
    plt.show()
