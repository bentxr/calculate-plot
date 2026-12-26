# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.lines as mlines
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(6, 4))
ax.plot([1, 3, 2])
a = mlines.Line2D([0], [0], color='b', lw=4, label='a line')
b = mlines.Line2D([0], [0], marker='o', color='w', label='a point', markerfacecolor='g', markersize=15)
c = mlines.Line2D([], [], ls='--', c='r', marker='s', fillstyle='left', markeredgecolor='k', label='dashes')
d = mpatches.Patch(facecolor='orange', edgecolor='r', label='a patch')
ax.legend(handles=[a, b, c, d], loc='upper left')
fig.legend([a, c], ['one', 'two'], loc='lower right')

if __name__ == "__main__":
    plt.show()
