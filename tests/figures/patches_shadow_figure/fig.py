# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 1, figsize=(5, 4))
base = mpatches.Circle((0.3, 0.3), 0.2, fc='C1')
axs.add_patch(base)
p = mpatches.Shadow(base, 4, -4)
axs.add_patch(p)
sh2 = mpatches.Shadow(base, -6, 6, shade=0.3, alpha=0.2, fc='b')
axs.add_patch(sh2)
base.set_radius(0.25)
f1 = mpatches.Rectangle((0.05, 0.05), 0.2, 0.1, fc='C2')
fig.add_artist(f1)
f2 = mpatches.Circle((0.9, 0.9), 0.05, fc='C3', zorder=-1)
fig.add_artist(f2)
f1.set_alpha(0.5)
f1.set_gid('mine')
f3 = mpatches.Ellipse((0.95, 0.5), 0.3, 0.2)
fig.add_artist(f3)
f2.remove()
fig.savefig('x.png', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
