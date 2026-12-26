# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 4, figsize=(11, 2.8))
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[3].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0].spines.left.set_bounds(1, 5)
axs[0].spines.bottom.set_bounds(low=2)
axs[0].spines.top.set_bounds((0, 3))
axs[0].spines.right.set_bounds(high=4)
axs[1].spines[:].set_color('tab:green')
axs[1].spines[:].set_linewidth(3)
axs[1].spines.top.set_linestyle('--')
axs[1].spines.right.set_capstyle('butt')
axs[2].spines[:].set(visible=False)
axs[2].spines.bottom.set_visible(True)
axs[2].spines.bottom.set_alpha(0.4)
axs[2].spines.bottom.set_zorder(0.5)
axs[3].spines.top.set_edgecolor((1, 0, 0, 0.5))
axs[3].spines.top.set_facecolor('b')
axs[3].spines.left.set_hatch('/')
axs[3].spines[['left']].set(lw=4, ec='0.5', bounds=(1, 2))
axs[3].spines.bottom.set_ec('m')

if __name__ == "__main__":
    plt.show()
