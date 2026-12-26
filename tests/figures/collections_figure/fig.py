# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(4, 3))
l = mcoll.LineCollection([[[0.1, 0.95], [0.9, 0.95]], [[0.1, 0.05], [0.9, 0.05]]], colors=['r', 'b'], lw=3)
fig.add_artist(l)
x = mpatches.Circle((0.5, 0.5), 0.1)
pc = mcoll.PatchCollection([x], transform=fig.transFigure, fc='C1')
fig.add_artist(pc)
l.set_segments([[[0.1, 0.97], [0.9, 0.97]]])

if __name__ == "__main__":
    plt.show()
