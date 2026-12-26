# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
b = axs[0].bar([1, 2, 3], [3, 1, 2], yerr=0.2)
b[0].set_facecolor('r')
b[-1].set_hatch('//')
b[1].set_height(2.5)
b[1].set(ec='k', lw=2, ls='--')
b.set_label('bars')
axs[0].legend()
plt.setp(b, alpha=0.5)
b.errorbar.set_label('err')
n, bins, ps = axs[1].hist([1, 1, 2, 3, 3, 3], bins=3)
ps[1].set_color('m')
plt.setp(ps, 'linewidth', 3, 'edgecolor', 'k')
one, two = axs[1].barh([1, 2], [0.5, 1])
two.set_xy((0.2, 1.5))
one.set_bounds(0, 0, 1, 0.5)
one.set_angle(10)
f = axs[2].fill([0, 1, 1], [0, 0, 1], 'b', [2, 3, 3], [0, 0, 1], 'r')
f[0].set_alpha(0.3)
f[1].set_fill(False)
f[1].set_xy([[2, 0], [3, 0], [2.5, 2]])
sp = axs[2].axvspan(0.5, 1.5)
sp.set_fc('0.8')
sp.set_zorder(0)
sp.set_width(0.2)

if __name__ == "__main__":
    plt.show()
