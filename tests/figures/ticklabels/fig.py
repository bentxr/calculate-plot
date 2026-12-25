# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(3, 3, figsize=(10, 8))
axs[0, 0].plot([0, 1, 2], [1, 3, 2])
axs[0, 1].plot([0, 1, 2], [1, 3, 2])
axs[0, 2].plot([0, 1, 2], [1, 3, 2])
axs[1, 0].plot([0, 1, 2], [1, 3, 2])
axs[1, 1].plot([0, 1, 2], [1, 3, 2])
axs[1, 2].plot([0, 1, 2], [1, 3, 2])
axs[2, 0].plot([0, 1, 2], [1, 3, 2])
axs[2, 1].plot([0, 1, 2], [1, 3, 2])
axs[2, 2].plot([0, 1, 2], [1, 3, 2])
axs[0, 0].set_xticks([0, 1, 2])
axs[0, 0].set_xticklabels(['zero', 'one', 'two'], rotation=30, fontdict={'color': 'red', 'rotation': 60})
axs[0, 1].set_xticklabels(['a', 'b', None, 3, 2.5])
axs[0, 1].set_yticklabels([])
axs[0, 2].set_xticks([0.5, 1, 1.5], minor=True)
axs[0, 2].set_xticklabels(['x', 'y', 'z'], minor=True, color='blue')
axs[1, 0].set_xticklabels(['p', 'q', 'r'], fontsize=14, ha='right')
axs[1, 0].margins(0.3)
axs[1, 1].set_yscale('log')
axs[1, 1].set_yticklabels(['u', 'v'], minor=True)
axs[1, 1].set_yticks([1, 2, 3])
axs[1, 1].set_yticklabels(['i', 'ii', 'iii'])
axs[1, 2].minorticks_on()
axs[1, 2].set_xticklabels(['m', 'n', 'o'], minor=True, size=6)
axs[2, 0].set_xticklabels(['a'])
axs[2, 0].set_xticks([0, 2])
axs[2, 1].set_yticks([1, 2, 3], ['l', 'm', 'n'])
axs[2, 1].set_yticklabels(['L', 'M', 'N'])
axs[2, 2].set_xticklabels('abc')

if __name__ == "__main__":
    plt.show()
