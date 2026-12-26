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

fig, axs = plt.subplots(2, 2, figsize=(9, 7))
t = patheffects.withTickedStroke()
ta = patheffects.withTickedStroke(spacing=7, angle=135)
tl = patheffects.TickedStroke((2, 2), length=2.0, angle=60, linewidth=2, foreground='r')
tw = patheffects.withTickedStroke(angle=-90, length=1)
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], path_effects=[t], label='ticks')
axs[0, 0].legend()
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5], lw=3, path_effects=[ta])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], '--', path_effects=[tl, tw])
cs = axs[1, 0].contour([[0, 1, 2], [1, 3, 4], [2, 4, 6]], levels=[1.5, 3.5])
cs.set(path_effects=[t])
p = mpatches.Ellipse((0.5, 0.5), 0.7, 0.4, fc='none', ec='b', path_effects=[tw])
axs[1, 1].add_patch(p)
axs[1, 1].plot([0.1, 0.1001, 0.1002], [0.1, 0.1, 0.1001], path_effects=[t])

if __name__ == "__main__":
    plt.show()
