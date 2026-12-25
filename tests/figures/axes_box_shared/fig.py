# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from cycler import cycler

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6), layout='constrained')
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
a = axs[0, 0].twinx()
a.plot([0, 1], [5, 6])
a.set_box_aspect('0.5')
a.set_anchor('S', share=True)
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
b = axs[0, 1].twiny()
b.set_position([0.4, 0.6, 0.2, 0.2], which='active')
b.reset_position()
axs[0, 2].plot([1, 2, 5], [1, 3, 2])
axs[0, 2].sharex(axs[0, 2])
axs[0, 2].set(fc=('C1', 0.25), prop_cycle=cycler(color=['k', 'r']), adjustable='datalim', aspect=2)
axs[0, 2].plot([1, 5], [3, 1])
axs[1, 0].plot([1, 4, 70], [1, 3, 2])
axs[1, 0].set_xscale('log', base=2)
axs[1, 1].plot([1, 9, 30], [1, 3, 2])
axs[1, 1].sharex(axs[1, 0])
axs[1, 2].plot([1, 9, 30], [1, 3, 2])
axs[1, 2].sharey(axs[1, 1])
axs[1, 2].set_yscale('symlog')
axs[1, 2].set_facecolor(None)

if __name__ == "__main__":
    plt.show()
