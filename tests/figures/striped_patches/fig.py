# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
a = mpatches.Rectangle((0.1, 0.1), 0.3, 0.3, fill=False, edgecolor='blue', edgegapcolor='orange', linestyle='--', linewidth=3)
axs[0, 0].add_patch(a)
b = mpatches.Ellipse((0.7, 0.3), 0.3, 0.2, edgecolor='red', edgegapcolor='yellow', linestyle=':', linewidth=3, alpha=0.5, hatch='/')
axs[0, 0].add_patch(b)
c = mpatches.Polygon([[0.1, 0.6], [0.3, 0.9], [0.4, 0.6]], fill=False, edgecolor='green', edgegapcolor='purple', linestyle='-.', linewidth=3)
axs[0, 0].add_patch(c)
d = mpatches.Circle((0.7, 0.7), 0.1, edgecolor='green', edgegapcolor='purple', linewidth=3)
axs[0, 0].add_patch(d)
s = axs[0, 1].axhspan(0.2, 0.6, ec='k', ls='--', lw=4, facecolor='0.8')
s.set_edgegapcolor('r')
e = mpatches.Rectangle((0.1, 0.7), 0.5, 0.2, ec='b', ls=(2, (3, 2)), lw=5)
e.set_alpha(0.3)
e.set_edgegapcolor('r')
axs[0, 1].add_patch(e)
axs[1, 0].bar([1, 2], [2, 3], edgecolor='k', linestyle='--', linewidth=3, edgegapcolor='w', label='bars')
axs[1, 0].legend()
g = mpatches.Rectangle((0.2, 0.2), 0.5, 0.5, ec='b', ls='--', lw=0, edgegapcolor='r')
axs[1, 1].add_patch(g)
h = mpatches.Rectangle((0.3, 0.3), 0.5, 0.5, ec='b', ls='--', lw=4, edgegapcolor='r')
h.set_edgegapcolor(None)
axs[1, 1].add_patch(h)

if __name__ == "__main__":
    plt.show()
