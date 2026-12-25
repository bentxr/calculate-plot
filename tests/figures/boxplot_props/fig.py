# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3.4))
axs[0].boxplot([[1, 2, 3, 4, 9], [2, 3, 4, 5, 6]], boxprops={'color': 'C0', 'lw': 2}, whiskerprops={'linestyle': '--'}, capprops={'linewidth': 3}, medianprops={'color': 'r', 'solid_capstyle': 'round'}, flierprops={'marker': 's', 'markerfacecolor': 'g'})
axs[1].boxplot([[1, 2, 3, 4, 9], [2, 3, 4, 5, 16]], patch_artist=True, boxprops={'color': 'C3', 'facecolor': 'C1', 'linestyle': ':'}, sym='r+', flierprops={'ms': 10})
axs[2].boxplot([[1, 2, 3, 4, 9]], showmeans=True, meanprops={'marker': '*', 'markersize': 12, 'ls': '-'}, widths=0.6)

if __name__ == "__main__":
    plt.show()
