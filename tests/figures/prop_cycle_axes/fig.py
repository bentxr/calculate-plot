# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from cycler import cycler

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].set_prop_cycle(color=['red', 'green', 'blue'], marker=['o', '+', 'x'])
axs[0, 0].plot([0, 1], [0, 1])
axs[0, 0].plot([0, 1], [1, 2])
axs[0, 0].plot([0, 1], [2, 3])
axs[0, 0].plot([0, 1], [3, 4])
axs[0, 1].plot([0, 1], [0, 1])
axs[0, 1].set_prop_cycle('linestyle', ['-', '--', ':'])
axs[0, 1].plot([0, 1], [1, 2])
axs[0, 1].plot([0, 1], [2, 3])
axs[0, 1].plot([0, 1], [3, 4])
axs[0, 1].bar([2], [3])
axs[0, 2].set_prop_cycle(c='rgb', lw=[1, 3, 5])
axs[0, 2].plot([0, 1], [0, 1])
axs[0, 2].plot([0, 1], [1, 2])
axs[0, 2].plot([0, 1], [2, 3])
axs[0, 2].plot([0, 1], [3, 4])
axs[0, 2].bar([2, 3], [1, 2])
axs[0, 2].scatter([2], [4])
axs[1, 0].plot([0, 1], [0, 1])
axs[1, 0].plot([0, 1], [1, 2])
axs[1, 0].set_prop_cycle(None)
axs[1, 0].plot([0, 1], [3, 3])
axs[1, 1].set_prop_cycle(cycler(color=['c', 'm'], linewidth=[2, 4]))
axs[1, 1].plot([0, 1], [0, 1])
axs[1, 1].plot([0, 1], [1, 2])
axs[1, 1].plot([0, 1], [2, 3])
axs[1, 1].fill([0, 1, 1], [0, 0, 3])
axs[1, 2].set_prop_cycle(color=[(0.1, 0.2, 0.3), '0.5'])
axs[1, 2].hist([[1, 2, 2], [2, 3, 3]])
axs[1, 2].pie([1, 2, 3])

if __name__ == "__main__":
    plt.show()
