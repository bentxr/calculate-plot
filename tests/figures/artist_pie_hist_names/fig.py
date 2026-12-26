# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
we, te, au = axs[0].pie([1, 2, 3], labels=['a', 'b', 'c'], autopct='%d')
we[1].set_radius(0.7)
we[0].set_width(0.4)
we[2].set_theta2(300)
te[0].set_color('r')
plt.setp(au, color='w', size=14)
we[0].set_center((0.1, 0.1))
n, b, sets = axs[1].hist([[1, 1, 2], [2, 3, 3]], bins=3)
sets[1].set_label('second')
plt.setp(sets[0], facecolor='g', hatch='/')
axs[1].legend()
bl = axs[1].bar_label(sets[0])
bl[0].set_text('first')
n2, b2, p2 = axs[2].hist([[1, 1, 2], [2, 3, 3]], bins=3, histtype='step')
p2[0][0].set_linewidth(4)
p2[1][0].set_linestyle(':')
sp = axs[2].step([1, 2, 3], [1, 2, 1])
sp[0].set_drawstyle('steps-post')

if __name__ == "__main__":
    plt.show()
