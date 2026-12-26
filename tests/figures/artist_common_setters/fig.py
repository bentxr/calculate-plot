# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
l = axs[0].plot([1, 3, 2])
plt.setp(l, url='http://a', gid='g1', sketch_params=2, snap=True, rasterized=False, in_layout=False)
l[0].set_sketch_params(3, 50, 2)
b = axs[0].bar([0, 1], [1, 2])
b[0].set_sketch_params(None)
b[0].set_joinstyle('round')
b[0].set_capstyle('round')
b[0].set(lw=5, ec='k', aa=False, url='u', gid='g2')
b[1].set_zorder(10)
b[1].set_visible(False)
b[1].set_alpha(0.2)
t = axs[0].text(0, 2, 't')
t.set(gid='g3', clip_on=True, zorder=9)
v = axs[0].axvline(1)
v.set_mfc(None)
v.update({'lw': 4, 'c': 'r'})
v.set_dashes((None, None))
v.set_xdata([0.5, 0.5])
axs[0].containers[0][0].set_facecolor('y')
f = axs[1].fill_between([0, 1], [1, 2])
f.set(gid='g4', url='w', ec='face', aa=False, lw=3)
axs[1].collections[0].set_alpha(0.5)
sc = axs[1].scatter([0, 1], [2, 2], c=['r', 'g'])
sc.set_urls(['p', 'q'])
sc.set_hatch('x')
f.set_urls(['r'])
m = axs[1].spy([[1, 0], [0, 1]], marker='s')
m.set_ms(20)
plt.setp(axs, xlim=[-1, 3])
plt.setp([axs[0], axs[1]], 'ylabel', 'both')
fig.axes[1].yaxis.label.set_color('b')

if __name__ == "__main__":
    plt.show()
