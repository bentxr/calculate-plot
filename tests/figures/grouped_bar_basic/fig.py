# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].grouped_bar([[1, 3, 2], [2, 1, 4]], tick_labels=['A', 'B', 'C'], labels=['one', 'two'])
axs[0, 0].legend()
axs[0, 1].grouped_bar({'first': [1, 2.5], 'second': [3, 1], 'third': [2, 2]}, orientation='horizontal', group_spacing=0.5, bar_spacing=0.25, tick_labels=['x', 'y'], colors=['C4', 'gold'])
axs[0, 1].legend()
axs[1, 0].grouped_bar([[1, 3, 2], [2, 1, 4], [3, 3, 3]], positions=[10, 20, 30], hatch=['/', '..'], edgecolor=['k', 'r'], linewidth=[1, 2], linestyle=['-', '--', ':'], alpha=0.6)
axs[1, 1].grouped_bar(np.array([[1, 2], [3, 4], [2, 1]], dtype=np.float64), labels=['u', 'v'], ec=['k', 'r', 'g'], facecolor='none')

if __name__ == "__main__":
    plt.show()
