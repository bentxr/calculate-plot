# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.lines as mlines

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
a = mlines.Line2D([0, 1, 3], [2, -1, 4], linewidth=3, color='C2', marker='^', markevery=2, drawstyle='steps-mid')
axs[0].add_line(a)
axs[0].autoscale_view()
a.set_alpha(0.5)
b = mlines.Line2D([0.2, 0.8], [0.3, 0.9], transform=axs[1].transAxes, linestyle=(0, [4, 2]), gapcolor='y', linewidth=5, solid_capstyle='round', dash_capstyle='butt', antialiased=False)
axs[1].add_artist(b)
d = mlines.Line2D([0, 2], [0, 30], linewidth=None, color=None, marker=None, zorder=5)
d.set_linewidth(4)
axs[1].add_line(d)
axs[1].relim()
axs[1].autoscale_view()
e = mlines.Line2D([0.5, 0.5], [0.05, 0.95], color='k', lw=2, marker='D')
fig.add_artist(e)
axs[0].legend()

if __name__ == "__main__":
    plt.show()
