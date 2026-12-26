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

fig, axs = plt.subplots(1, 3, figsize=(12, 4))
n = patheffects.Normal()
sp = patheffects.SimplePatchShadow()
sh = patheffects.withSimplePatchShadow((4, -4), shadow_rgbFace='b', alpha=0.5)
sr = patheffects.SimplePatchShadow((5, 5), rho=0.8, alpha=1.0)
s = patheffects.Stroke(linewidth=6, foreground='g')
pp = patheffects.PathPatchEffect((3, -3), fc='none', ec='r', hatch='/')
axs[0].bar([1, 2, 3], [3, 1, 2], color=['r', 'g', 'b'], path_effects=[sp, n], label='bars')
axs[0].legend()
p = mpatches.Circle((0.5, 0.5), 0.3, fc='y', ec='k', hatch='x', path_effects=[sh])
axs[1].add_patch(p)
b = mpatches.FancyBboxPatch((0.1, 0.1), 0.3, 0.2, fc='c', path_effects=[sr, s, n], boxstyle='round,pad=0.05')
axs[1].add_patch(b)
axs[1].annotate('arrow', (0.9, 0.9), (0.3, 0.8), arrowprops={'arrowstyle': '->', 'path_effects': [s, n]}, path_effects=[s, n])
axs[2].fill([0, 1, 1, 0.5], [0, 0, 1, 0.4], path_effects=[pp, n], fc='none')

if __name__ == "__main__":
    plt.show()
