# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

with plt.xkcd():
    fig, axs = plt.subplots(2, 2, figsize=(9, 7))
    axs[0, 0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], label='line')
    axs[0, 0].plot([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5], 'o--', ms=10, label='$x^2$ marks')
    axs[0, 0].legend()
    axs[0, 0].set_title('Title')
    axs[0, 0].set_xlabel('label')
    axs[0, 1].bar([1, 2, 3], [3, 1, -2], hatch='/')
    axs[0, 1].annotate('note', (2, 1), (1.5, 2.5), arrowprops={'arrowstyle': '->'}, bbox={'fc': 'y', 'boxstyle': 'round'})
    axs[0, 1].grid(True)
    axs[1, 0].scatter([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], s=[20, 40, 60, 80, 100, 120], c=[0, 1, 2, 3, 4, 5])
    axs[1, 0].fill_between([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], alpha=0.3)
    axs[1, 0].errorbar([0, 1, 2, 3, 4, 5], [2, 2, 2, 2, 2, 2], yerr=0.5, capsize=4)
    axs[1, 1].pie([1, 2, 3], labels=['a', 'b', 'c'], autopct='%d')
    fig.suptitle('Sup')
fig.text(0.01, 0.01, 'plain again')

if __name__ == "__main__":
    plt.show()
