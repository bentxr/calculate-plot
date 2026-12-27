# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 9])
a0 = fig.add_subplot(3, 3, 1, projection='3d')
a0.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], 0.5, 0.2, 0.3, label='all')
a0.legend()
a1 = fig.add_subplot(3, 3, 2, projection='3d')
a1.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], [[0.3, 0.1, 0.5, 0.2, 0.4, 0.6], [0.0, 0.7, 1.5, 2.1, 3.0, 3.6]], fmt='o', capsize=4, ecolor='r', elinewidth=2, capthick=2)
a2 = fig.add_subplot(3, 3, 3, projection='3d')
a2.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], xerr=[0.3, 0.1, 0.5, 0.2, 0.4, 0.6], yerr=0.4, fmt='none', capsize=3)
a2.plot([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9])
a3 = fig.add_subplot(3, 3, 4, projection='3d')
a3.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], 0.6, zuplims=True, fmt='.')
a4 = fig.add_subplot(3, 3, 5, projection='3d')
a4.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], 0.6, 0.3, zlolims=[True, False, True, False, True, False], yuplims=[False, False, True, False, False, True], capsize=3, fmt='s', color='g')
a5 = fig.add_subplot(3, 3, 6, projection='3d')
a5.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], 0.6, 0.3, 0.3, errorevery=2, barsabove=True, linewidth=3, alpha=0.5, marker='o')
a6 = fig.add_subplot(3, 3, 7, projection='3d')
a6.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], [float('nan'), 0.1, 0.5, 0.2, 0.4, 0.6], 0.2, fmt='o', linestyle='', zorder=5)
a7 = fig.add_subplot(3, 3, 8, projection='3d')
a7.errorbar(1, 2, 3, 1, 1, 1, capsize=5, fmt='o')
a8 = fig.add_subplot(3, 3, 9, projection='3d')
a8.errorbar([0.0, 0.7, 1.5, 2.1, 3.0, 3.6], [2.0, 1.1, 0.3, -0.4, 0.9, 1.7], [1.0, 3.0, -1.0, 2.5, 0.7, 1.9], [0.3, 0.1, 0.5, 0.2, 0.4, 0.6], [0.3, 0.1, 0.5, 0.2, 0.4, 0.6], [0.3, 0.1, 0.5, 0.2, 0.4, 0.6], axlim_clip=True)
a8.set_xlim(0.5, 3)

if __name__ == "__main__":
    plt.show()
