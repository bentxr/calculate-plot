# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3)
axs[0, 0].pcolormesh([[0.79, 0.82, 0.49, 0.26], [0.0, 0.66, 0.47, 0.76], [0.37, 0.77, 0.27, 0.8]], alpha=[[0.73, 0.41, 0.54, 0.68], [0.19, 0.55, 0.81, 0.27], [0.8, 0.69, 0.84, 0.34]], edgecolors='k')
axs[0, 1].pcolormesh([[0.09, 0.8, 0.8, 0.45], [0.09, 0.2, 0.63, 0.29], [0.95, 0.59, 0.2, 0.66]], alpha=[0.36, 0.93, 0.91, 0.51, 0.64, 0.7, 0.81, 0.98, 0.03, 0.36, 0.6, 0.3], cmap='magma', edgecolors='face')
axs[0, 2].pcolormesh([[0.59, 0.09, 0.88, 0.53, 0.12], [0.66, 0.31, 0.2, 0.48, 0.14], [0.21, 0.87, 0.7, 0.01, 0.78], [0.02, 0.33, 0.9, 0.62, 0.31]], alpha=[[0.38, 0.39, 0.13, 1.0, 0.05], [0.42, 0.75, 0.4, 0.98, 0.25], [0.98, 0.89, 0.67, 0.89, 0.45], [0.83, 0.8, 0.52, 0.47, 0.71]], shading='gouraud')
axs[1, 0].pcolor([[0.41, 0.09, 0.75], [0.27, 0.49, 0.78]], alpha=[[0.17, 0.02, 0.12], [0.59, 0.36, 0.26]])
axs[1, 1].scatter([0, 1, 2, 3], [0, 1, 2, 3], c=[0, 1, 2, 3], alpha=[0.1, 0.4, 0.7, 1], edgecolors='k', s=90)
axs[1, 1].scatter([0, 1, float('nan'), 3], [1, 2, 3, 4], c=[0, 1, 2, 3], alpha=[0.1, 0.4, 0.7, 1])
axs[1, 2].scatter([0, 1, 2, 3], [0, 1, 2, 3], c='r', alpha=[0.1, 0.4, 0.7, 1], label='p', s=60)
axs[1, 2].scatter([0, 1, 2, 3], [1, 2, 3, 4], c=['r', 'g', 'b', 'k'], alpha=[0.1, 0.4, 0.7, 1], marker='x')
axs[1, 2].legend()
axs[2, 0].tripcolor([0, 1, 0, 1], [0, 0, 1, 1], [1, 2, 3, 4], alpha=[0.2, 0.8])
axs[2, 1].tripcolor([0, 1, 0, 1], [0, 0, 1, 1], [1, 2, 3, 4], shading='gouraud', alpha=[0.2, 0.8, 0.1, 1])
axs[2, 2].scatter([0, 1, 2, 3], [0, 1, 2, 3], alpha=[0.1, 0.9], s=200)

if __name__ == "__main__":
    plt.show()
