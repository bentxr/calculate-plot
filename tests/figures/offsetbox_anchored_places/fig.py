# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(9, 4))
a = offsetbox.AnchoredText('no frame', 'upper left', frameon=False, prop={'fontsize': 'large', 'weight': 'bold'})
axs[0].add_artist(a)
b = offsetbox.AnchoredText('round', 'lower left', prop={'color': 'b'})
b.patch.set_boxstyle('round,pad=0.,rounding_size=0.2')
axs[0].add_artist(b)
d = offsetbox.AnchoredText('above', 'lower left', bbox_to_anchor=(0.0, 1.0), bbox_transform=axs[1].transAxes, borderpad=0.0)
axs[1].add_artist(d)
e = offsetbox.AnchoredText('in a box', 'center', bbox_to_anchor=(0.5, 0.5, 0.4, 0.3), bbox_transform=axs[1].transAxes, zorder=10)
e.patch.set(facecolor='wheat', alpha=0.5, hatch='//')
axs[1].add_artist(e)
f = offsetbox.AnchoredText('pixels', 'upper right', bbox_to_anchor=[600, 200])
axs[1].add_artist(f)
g = offsetbox.AnchoredText('$x^2$ y', 'lower right', pad=1.5, borderpad=2)
axs[1].add_artist(g)

if __name__ == "__main__":
    plt.show()
