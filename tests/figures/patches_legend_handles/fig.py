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
ln = axs[0].plot([1, 2])
r = mpatches.Patch(color='red', label='The red data')
h = mpatches.Patch(facecolor='b', edgecolor='k', hatch='/', label='hatched', alpha=0.5)
ci = mpatches.Circle((0, 0), 1, fc='g', label='circle')
axs[0].legend(handles=[r, h, ci])
l1 = axs[1].plot([1, 2], label='a')
l2 = axs[1].plot([2, 1], label='b')
first = axs[1].legend(handles=l1, loc='upper center')
axs[1].add_artist(first)
axs[1].legend(handles=l2, loc='lower center')

if __name__ == "__main__":
    plt.show()
