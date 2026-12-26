# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].plot([0.1, 0.8, 0.3, 0.6, 0.2, 0.9], color='orange', gapcolor='blue', linestyle='--', lw=5, label='blue in orange')
axs[0, 0].plot([1.1, 1.8, 1.3, 1.6, 1.2, 1.9], color='red', gapcolor='black', linestyle=(0, (2, 5, 4, 2)), lw=5, label='black in red', alpha=0.5)
axs[0, 0].legend(handlelength=5)
axs[0, 1].plot([0.1, 0.8, 0.3, 0.6, 0.2, 0.9], gapcolor='r', lw=4)
l = axs[0, 1].plot([1.1, 1.8, 1.3, 1.6, 1.2, 1.9], 'o:', lw=3)
l[0].set_gapcolor((0, 1, 0, 0.4))
axs[1, 0].axhline(0.5, ls='-.', lw=6, gapcolor='0.7')
axs[1, 0].axvline(0.5, ls='--', lw=0, gapcolor='r')
axs[1, 0].axline((0, 0), slope=1, ls=':', lw=4, gapcolor='C3')
m = axs[1, 1].plot([0.1, 0.8, 0.3, 0.6, 0.2, 0.9], ls='--', lw=4, gapcolor='g')
m[0].set_gapcolor(None)
axs[1, 1].step([0, 1, 2, 3, 4, 5], [0.1, 0.8, 0.3, 0.6, 0.2, 0.9], ls=(3, (4, 1, 1, 2)), lw=4, gapcolor='y', dash_capstyle='round')

if __name__ == "__main__":
    plt.show()
