# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 9])
light = colors.LightSource(90, 45)
a0 = fig.add_subplot(3, 3, 1, projection='3d')
a0.bar([0, 1, 2, 3], [1, 3, 2, -1], zs=2, zdir='y')
a0.bar([0, 1, 2, 3], [2, 1, 2, 1], 1, 'y', color=['r', 'g', 'b', 'k'], alpha=0.8)
a1 = fig.add_subplot(3, 3, 2, projection='3d')
a1.bar([0, 1, 2], [1, 2, 3], zs=[0, 1, 2], zdir='x', width=0.5, edgecolor='k', label='bars')
a1.legend()
a2 = fig.add_subplot(3, 3, 3, projection='3d')
a2.bar([0, 1, 2], [1, 2, 3])
a2.plot([0, 1], [0, 1], [0, 1])
a2.scatter([0, 1], [0, 1], [1, 0])
a3 = fig.add_subplot(3, 3, 4, projection='3d')
a3.bar3d([0, 1, 2], [0, 1, 2], 0, 0.8, 0.7, [1, 3, 2])
a4 = fig.add_subplot(3, 3, 5, projection='3d')
a4.bar3d([0, 1, 2], [0, 1, 2], [0, 0, 1], 0.8, 0.7, [1, 3, -2], color=['r', 'g', 'b'], edgecolor='k', alpha=0.7)
a5 = fig.add_subplot(3, 3, 6, projection='3d')
a5.bar3d([0, 1], [0, 1], 0, 1, 1, [1, 2], ['r', 'g', 'b', 'c', 'm', 'y', 'r', 'g', 'b', 'c', 'm', 'y'], linestyle='--', edgecolors='k')
a6 = fig.add_subplot(3, 3, 7, projection='3d')
a6.bar3d(0, 0, 0, 1, 1, 1, color='#00ceaa', shade=False, linewidth=2)
a7 = fig.add_subplot(3, 3, 8, projection='3d')
a7.bar3d([0, 1, 2], [0, 1, 2], 0, 1, 1, [1, 3, 2], lightsource=light, color='w', axlim_clip=True)
a7.set_zlim(0, 2.5)
a8 = fig.add_subplot(3, 3, 9, projection='3d')
a8.bar([0, 1, 2], [1, 2, 3], axlim_clip=True, bottom=0.5, hatch='/')
a8.set_ylim(0, 4)

if __name__ == "__main__":
    plt.show()
