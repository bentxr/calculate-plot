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
l = ax.loglog([1, 10, 100], [1, 50, 20], lw=12)
p = mpatches.Polygon([[2, 2], [60, 3], [20, 40]], transform=ax.transData)
l[0].set_clip_path(p)

if __name__ == "__main__":
    plt.show()
