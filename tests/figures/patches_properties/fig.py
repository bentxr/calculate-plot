# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
p = mpatches.Rectangle((0.1, 0.1), 0.3, 0.3, transform=axs[0].transAxes, fc='C1', clip_on=False, visible=True, zorder=5, antialiased=False)
axs[0].add_patch(p)
p = mpatches.Circle((0.5, 0.5), 0.2, transform=fig.transFigure, fc='C2', alpha=0.3, lw=3, ec='k', capstyle='projecting', joinstyle='round', label='_x')
axs[0].add_patch(p)
p = mpatches.Rectangle((2, 2), 1, 1, gid='g', url='u', hatch='x', hatchcolor='r', ls=(0, (3, 1)))
axs[0].add_patch(p)
axs[0].autoscale_view()
p = mpatches.Circle((1, 1), 0.5, fc='C4', snap=True)
axs[1].add_artist(p)
axs[1].plot([0, 2], [0, 2])
p.set_visible(False)
iv = mpatches.Rectangle((0, 0), 5, 5, fill=False)
axs[1].add_patch(iv)
iv.set_visible(False)
axs[1].relim(visible_only=True)
axs[1].autoscale_view()
p = mpatches.Ellipse((1.5, 0.5), 0.5, 0.2, color='C5', sketch_params=2)
axs[1].add_patch(p)

if __name__ == "__main__":
    plt.show()
