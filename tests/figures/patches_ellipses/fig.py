# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3.5))
p = mpatches.Circle((1, 1), 0.5, fc='C1', ec='k')
axs[0].add_patch(p)
p = mpatches.Circle((3, 1), radius=0.7, fill=False, ls='--', lw=2, color='g')
axs[0].add_patch(p)
p = mpatches.Ellipse((2, 3), 2, 1, angle=30, facecolor='C2', alpha=0.5, hatch='/')
axs[0].add_patch(p)
big = mpatches.Circle((-3, 0))
axs[0].add_patch(big)
big.set_radius(1)
big.set_center((0, 4))
axs[0].autoscale_view()
pc = plt.Circle((0.5, 0.5), 0.2, color='r')
axs[1].add_patch(pc)
p = mpatches.Annulus((0.5, 0.5), 0.45, 0.1, fc='C3')
axs[1].add_patch(p)
an = mpatches.Annulus((1.5, 0.5), (0.6, 0.3), 0.1, 30, fc='C4')
axs[1].add_patch(an)
an.set_angle(60)
an.set_width(0.05)
an.set_semimajor(0.5)
an.set_semiminor(0.2)
an.set_center((1.4, 0.6))
axs[1].axis('equal')

if __name__ == "__main__":
    plt.show()
