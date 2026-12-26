# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(9, 7))
n = patheffects.Normal()
ls = patheffects.SimpleLineShadow()
lc = patheffects.SimpleLineShadow((3, -3), shadow_color=None, rho=0.6, alpha=0.8)
lr = patheffects.SimpleLineShadow(shadow_color='r', linewidth=5)
s = patheffects.Stroke(linewidth=6, foreground='k')
ws = patheffects.withStroke(linewidth=5, foreground='0.7', dashes={'dash_offset': 0, 'dash_list': [4, 2]})
cap = patheffects.Stroke(linewidth=8, foreground=(0.2, 0.4, 0.9, 0.5), capstyle='round', joinstyle='bevel', antialiased=False)
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], lw=2, path_effects=[ls, n], label='shadow')
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5], '--', lw=3, path_effects=[lc, n], label='coloured')
axs[0, 0].legend()
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], 'o-', ms=10, mew=2, path_effects=[s, n], label='markers')
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5], 's', ms=9, fillstyle='left', mfc='r', path_effects=[ws], label='half')
axs[0, 1].legend()
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], lw=2, ls=':', path_effects=[cap, n])
axs[1, 0].axhline(3, path_effects=[lr, n])
l = axs[1, 1].semilogy([1, 2, 3], [1, 10, 1000], '^-', path_effects=[ws])
axs[1, 1].tick_params(labelsize=12)

if __name__ == "__main__":
    plt.show()
