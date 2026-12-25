# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from cycler import cycler

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

with plt.rc_context({'xtick.color': 'r', 'xtick.direction': 'in', 'xtick.major.size': 9, 'xtick.labelsize': 6, 'xtick.alignment': 'left', 'ytick.labelcolor': 'b', 'ytick.major.pad': 9, 'ytick.minor.ndivs': 3, 'grid.color': 'g', 'grid.linestyle': ':', 'grid.alpha': 0.4, 'font.weight': 'bold', 'font.style': 'italic', 'hatch.color': 'm', 'lines.markerfacecolor': 'y', 'axes.prop_cycle': cycler(color=['m', 'c']), 'axes.autolimit_mode': 'round_numbers', 'axes.unicode_minus': False, 'mathtext.fontset': 'cm', 'figure.facecolor': '0.8', 'savefig.facecolor': '0.9'}):
    fig, axs = plt.subplots(1, 2, figsize=(7, 3))
    axs[0].plot([-1, 3, 2], 'C1o--', label='a')
    axs[0].minorticks_on()
    axs[0].grid(True)
    axs[0].legend()
    axs[1].stem([1, 3, 2])
    axs[1].fill_between([0, 1, 2], [1, 2, 1], hatch='x')
    axs[1].set_yscale('log')
    axs[1].set_title('log')

if __name__ == "__main__":
    plt.show()
