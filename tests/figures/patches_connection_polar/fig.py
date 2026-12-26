# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(4, 4), subplot_kw={'projection': 'polar'})
ax.plot([0, 1, 2], [1, 2, 3])
k = mpatches.ConnectionPatch((0.5, 1), (2, 2), 'polar', 'data', arrowstyle='->')
ax.add_artist(k)
p = mpatches.Rectangle((1, 1), 0.5, 1, fc='C1')
ax.add_patch(p)
p = mpatches.Circle((3, 2), 0.5, fc='C2')
ax.add_patch(p)
p = mpatches.Wedge((4, 2), 0.5, 0, 200, fc='C3')
ax.add_patch(p)

if __name__ == "__main__":
    plt.show()
