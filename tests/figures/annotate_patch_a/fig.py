# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
e = mpatches.Ellipse((0.2, 0.8), 0.2, 0.1, fc='y')
ax.add_patch(e)
ax.annotate('text', (0.8, 0.2), xytext=(0.15, 0.78), arrowprops={'arrowstyle': '->', 'patchA': e, 'shrinkA': 2})
ax.annotate('', (0.2, 0.2), xytext=(0.2, 0.8), arrowprops={'facecolor': 'b', 'patchA': e})

if __name__ == "__main__":
    plt.show()
