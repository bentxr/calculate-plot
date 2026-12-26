# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(9, 4))
n = patheffects.Normal()
ws = patheffects.withStroke(linewidth=4, foreground='r')
s = patheffects.Stroke(linewidth=3, foreground='g', alpha=0.5)
so = patheffects.Stroke((3, -3), linewidth=1, foreground='b')
sh = patheffects.withSimplePatchShadow()
sp = patheffects.SimplePatchShadow((4, -4), shadow_rgbFace='orange', alpha=0.7)
pp = patheffects.PathPatchEffect((4, -4), hatch='xxxx', facecolor='gray')
pq = patheffects.PathPatchEffect(edgecolor='white', linewidth=1.1, facecolor='black')
axs[0].text(0.1, 0.8, 'Stroked', fontsize=24, path_effects=[ws])
axs[0].text(0.1, 0.55, 'two\nlines', fontsize=16, rotation=20, color='w', path_effects=[s, so, n])
axs[0].text(0.5, 0.5, 'Shade', fontsize=26, path_effects=[sh])
axs[0].text(0.1, 0.1, '$\\frac{a}{b}+\\sqrt{x}$', fontsize=26, color='c', path_effects=[sp, n])
axs[1].text(0.05, 0.6, 'Hatch', fontsize=50, weight=1000, va='center', path_effects=[pp, pq])
axs[1].text(0.05, 0.2, 'fi $x$ ffi', fontsize=30, alpha=0.6, clip_on=True, bbox={'fc': 'y', 'path_effects': [sh]}, path_effects=[ws])
axs[1].set_title('Title', path_effects=[ws])
t = fig.suptitle('Sup')
t.set_path_effects([s, n])

if __name__ == "__main__":
    plt.show()
