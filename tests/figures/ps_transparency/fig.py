# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.plot([1, 3, 2], 's-', alpha=0.4, markersize=14, markeredgecolor='k', label='half')
ax.plot([2, 1, 3], 'o', alpha=0.0, label='none')
ax.plot([3, 2, 1], 'D', markerfacecolor='none', markeredgewidth=0)
ax.bar([0, 1, 2], [1, 2, 1], facecolor='none', edgecolor='C3', hatch='//')
ax.bar([0.5, 1.5], [1, 2], color=[0.2, 0.2, 0.2, 0.5], linewidth=0, hatch='x')
ax.scatter([0, 1, 2, 0.5, 1.5, 1.2, 0.8, 0.3, 0.6, 1.9], [0, 1, 2, 2, 1, 2, 3, 1.5, 2.5, 0.5], alpha=0.5, linestyle='--', edgecolors=['r', 'none'])
ax.legend()

if __name__ == "__main__":
    plt.show()
