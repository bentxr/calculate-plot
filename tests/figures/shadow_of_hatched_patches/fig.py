# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(4, 3))
s = patheffects.withSimplePatchShadow((1, 0))
t = patheffects.withSimplePatchShadow((6, -6), rho=0.6)
p = mpatches.Rectangle((0.1, 0.1), 0.3, 0.5, fc='y', ec='k', hatch='x', path_effects=[s])
ax.add_patch(p)
q = mpatches.Rectangle((0.5, 0.1), 0.3, 0.5, fc='none', ec='k', hatch='/', path_effects=[t])
ax.add_patch(q)

if __name__ == "__main__":
    plt.show()
