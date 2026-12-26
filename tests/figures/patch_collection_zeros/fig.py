# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches
import matplotlib.path as mpath

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
a = mpatches.RegularPolygon((-0.37, 1.09), 3)
p = mpath.Path([(-1.43, 1.47), (-1.73, -2.96), (2.43, -0.8), (-0.0, -1.91)], [1, 3, 3, 2])
b = mpatches.PathPatch(p)
c = mpatches.Rectangle((2.34, 2.46), 2.04, 1.09)
k = mcoll.PatchCollection([a, b, c])
ax.add_collection(k)

if __name__ == "__main__":
    plt.show()
