# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(8, 6))
axs[0, 0].hist('x', bins=5, data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[0, 0].hist('y', bins=5, weights='w', alpha=0.5, data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[0, 0].legend()
axs[0, 1].boxplot('x', data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[0, 2].violinplot('y', data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[1, 0].hist2d('x', 'y', bins=4, weights='w', data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[1, 1].hexbin('x', 'y', gridsize=5, data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[1, 2].ecdf('x', data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[1, 2].ecdf('u', 'w', data={'x': [1, 2, 2, 3, 3, 3, 4, 4, 5, 7], 'y': [2, 3, 1, 4, 3, 5, 4, 6, 5, 8], 'w': [1, 2, 1, 1, 3, 1, 1, 2, 1, 1], 'u': [3, 1, 4, 1.5, 9, 2, 6, 5, 3.5, 8]})
axs[1, 2].legend()

if __name__ == "__main__":
    plt.show()
