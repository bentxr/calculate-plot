# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

bn = colors.BoundaryNorm([0, 1, 2, 4], 256)
fig, ax = plt.subplots(figsize=(4.5, 3.0))
cs = ax.contour([[2.5, 1.797, 1.427, 1.39, 1.687, 2.317, 3.28, 4.577], [1.75, 1.047, 0.677, 0.64, 0.937, 1.567, 2.53, 3.827], [1.5, 0.797, 0.427, 0.39, 0.687, 1.317, 2.28, 3.577], [1.75, 1.047, 0.677, 0.64, 0.937, 1.567, 2.53, 3.827], [2.5, 1.797, 1.427, 1.39, 1.687, 2.317, 3.28, 4.577], [3.75, 3.047, 2.677, 2.64, 2.937, 3.567, 4.53, 5.827]], levels=[0.3, 0.7, 1.5, 3.1], norm=bn)
fig.colorbar(cs)

if __name__ == "__main__":
    plt.show()
