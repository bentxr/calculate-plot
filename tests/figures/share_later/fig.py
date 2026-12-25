# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 6))
axs[0, 0].plot([1, 2, 5], [1, 3, 2])
axs[0, 1].plot([1, 3, 5], [1, 4, 2])
axs[0, 2].plot([1, 4, 5], [1, 5, 2])
axs[1, 0].plot([2, 2, 5], [1, 3, 3])
axs[1, 1].plot([2, 3, 5], [1, 4, 3])
axs[1, 2].plot([2, 4, 5], [1, 5, 3])
axs[0, 0].sharex(axs[1, 0])
axs[1, 0].set_xlim(0, 8)
axs[0, 1].set_xlim(0, 3)
axs[1, 1].sharex(axs[0, 1])
axs[1, 1].sharey(axs[0, 1])
axs[1, 1].set_xticks([0, 1, 2])
axs[0, 2].set_yscale('log')
axs[1, 2].sharey(axs[0, 2])
axs[1, 2].plot([0, 9], [10, 40])

if __name__ == "__main__":
    plt.show()
