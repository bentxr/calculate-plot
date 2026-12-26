# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 2.6))
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0, 1, 2, 3, 4, 5])
axs[0].set_xticks([1, 2, 4], ['a', 'b', 'c'])
l = axs[0].get_xticklabels()
axs[1].set_xticks([0, 3, 5])
axs[1].set_xticklabels(l)
axs[1].set_yticks([1, 4], [l[2], 'plain'])

if __name__ == "__main__":
    plt.show()
