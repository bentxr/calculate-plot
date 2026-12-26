# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(12, 4))
n = patheffects.Normal()
ws = patheffects.withStroke(linewidth=3, foreground='y')
s = patheffects.Stroke(linewidth=5, foreground='c')
sh = patheffects.withSimplePatchShadow()
ls = patheffects.SimpleLineShadow()
sk = patheffects.Stroke(linewidth=3.75, foreground='k')
sb = patheffects.withSimplePatchShadow((6, -3), shadow_rgbFace='blue')
axs[0].imshow([[1, 2], [2, 3]])
a = axs[0].annotate('test', (1.0, 1.0), (0.0, 0), arrowprops={'arrowstyle': '->', 'connectionstyle': 'angle3', 'lw': 2}, size=20, ha='center', path_effects=[ws])
a.arrow_patch.set_path_effects([s, n])
axs[0].grid(True, linestyle='-', path_effects=[ws])
l = axs[1].plot([1, 3, 5, 4, 3], 'o-b', lw=4)
l[0].set_path_effects([ls, n])
axs[1].set_title('testing$^{123}$', path_effects=[ws])
g = axs[1].legend([l[0]], ['Line 1$^2$'], fancybox=True, loc='upper left')
g.legendPatch.set_path_effects([sh])
t = axs[1].text(2, 3, 'Drop test', color='white', bbox={'boxstyle': 'circle,pad=0.1', 'color': 'red'})
t.set_path_effects([sk, sb])
b = t.get_bbox_patch()
b.set_path_effects([sk, sb])
axs[2].semilogy([1, 10, 1000])
axs[2].grid(which='both', axis='y', path_effects=[ws])
axs[2].tick_params(axis='x', labelsize=14)

if __name__ == "__main__":
    plt.show()
