# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(9, 3))
i1 = a[0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]], alpha=0.4)
b1 = fig.colorbar(i1, ax=a[0])
b1.solids.set_edgecolor('face')
b1.outline.set_visible(False)
i2 = a[1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=a[1], extend='both', drawedges=True)
b2.outline.set_edgecolor('r')
b2.outline.set_linewidth(2)
b2.dividers.set_color('w')
i3 = a[2].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(i3, ax=a[2])
loc = mticker.MultipleLocator(5)
b3.set_ticks(loc)
b3.ax.invert_yaxis()

if __name__ == "__main__":
    plt.show()
