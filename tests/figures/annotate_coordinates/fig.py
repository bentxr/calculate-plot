# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(6, 5))
lines = ax.plot([0, 1], [0, 1])
ax.annotate('figure points', (60, 50), xycoords='figure points', color='C0', fontsize=6, annotation_clip=False)
ax.annotate('figure pixels', (90, 130), xycoords='figure pixels', color='C1', fontsize=7, annotation_clip=False)
ax.annotate('figure fraction', (0.6, 0.7), xycoords='figure fraction', color='C2', fontsize=8, annotation_clip=False)
ax.annotate('figure fontsize', (12, 9), xycoords='figure fontsize', color='C3', fontsize=9, annotation_clip=False)
ax.annotate('subfigure points', (60, 50), xycoords='subfigure points', color='C4', fontsize=6, annotation_clip=False)
ax.annotate('subfigure pixels', (90, 130), xycoords='subfigure pixels', color='C5', fontsize=7, annotation_clip=False)
ax.annotate('subfigure fraction', (0.6, 0.7), xycoords='subfigure fraction', color='C6', fontsize=8, annotation_clip=False)
ax.annotate('subfigure fontsize', (12, 9), xycoords='subfigure fontsize', color='C7', fontsize=9, annotation_clip=False)
ax.annotate('axes points', (60, 50), xycoords='axes points', color='C8', fontsize=6, annotation_clip=False)
ax.annotate('axes pixels', (90, 130), xycoords='axes pixels', color='C9', fontsize=7, annotation_clip=False)
ax.annotate('axes fraction', (0.6, 0.7), xycoords='axes fraction', color='C0', fontsize=8, annotation_clip=False)
ax.annotate('axes fontsize', (12, 9), xycoords='axes fontsize', color='C1', fontsize=9, annotation_clip=False)
ax.annotate('off points', (0.2, 0.3), xytext=(2, -2), textcoords='offset points', arrowprops={'arrowstyle': '->', 'shrinkA': 0})
ax.annotate('off pixels', (0.4, 0.3), xytext=(2, -3), textcoords='offset pixels', arrowprops={'arrowstyle': '->', 'shrinkA': 0})
ax.annotate('off fontsize', (0.6000000000000001, 0.3), xytext=(2, -4), textcoords='offset fontsize', arrowprops={'arrowstyle': '->', 'shrinkA': 0})
ax.annotate('mixed', (0.5, 20), xycoords=('data', 'axes points'), xytext=(5, 0.5), textcoords=('offset fontsize', 'figure fraction'), arrowprops={'width': 1})
ax.annotate('out', (1.5, 0.5))
ax.annotate('out drawn', (1.05, 0.5), annotation_clip=False)

if __name__ == "__main__":
    plt.show()
