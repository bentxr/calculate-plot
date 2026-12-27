# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[9, 6])
a0 = fig.add_subplot(2, 3, 1, projection='3d')
a0.text(0.1, 0.1, 0.1, 'plain')
a0.text(0.2, 0.5, 0.5, 'along x', 'x', color='r')
a0.text(0.5, 0.2, 0.5, 'along y', 'y')
a0.text(0.5, 0.5, 0.2, 'along z', 'z', fontsize=14)
a1 = fig.add_subplot(2, 3, 2, projection='3d')
a1.text(0.5, 0.5, 0.5, 'diagonal', [1, 1, 0], ha='center', bbox={'facecolor': 'yellow', 'alpha': 0.5})
a1.text(0.5, 0.5, 0, 'diagonal', [1, -1, 1])
a1.text2D(0.05, 0.95, 'on the figure', transform=a1.transAxes)
a2 = fig.add_subplot(2, 3, 3, projection='3d')
a2.text(2, 2, 2, 'outside')
a2.text(2, 2, 2, 'clipped', axlim_clip=True)
a2.text(0.5, 0.5, 0.5, 'inside', axlim_clip=True, zdir='x')
a3 = fig.add_subplot(2, 3, 4, projection='3d')
a3.set_xscale('log')
a3.set_xlim(1, 100)
a3.text(10, 0.5, 0.5, 'ten', 'x')
a3.text(-1, 0.5, 0.5, 'none')
a4 = fig.add_subplot(2, 3, 5, projection='3d')
a4.plot([0, 1], [0, 1], [0, 1])
a4.scatter([0.5], [0.5], [0.5], s=200)
a4.text(0.5, 0.5, 0.5, 'over')
a4.annotate('pane', [0, 0], xytext=[0.03, 0.03], arrowprops={'arrowstyle': '->'})
a5 = fig.add_subplot(2, 3, 6, projection='3d')
a5.text(0, 0, 0, '$\\alpha$ corner', 'y', va='top')
a5.view_init(-20, 140, 30)

if __name__ == "__main__":
    plt.show()
