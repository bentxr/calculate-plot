# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 5))
axs[0, 0].plot([1, 2, 5], [1, 1, 5])
axs[0, 1].plot([1, 2, 5], [1, 10, 5])
axs[0, 2].plot([1, 2, 5], [1, 100, 5])
axs[1, 0].plot([1, 2, 5], [1, 100, 5])
axs[1, 1].plot([1, 2, 5], [1, 1000, 5])
axs[1, 2].plot([1, 2, 5], [1, 10000, 5])
axs[0, 0].set_xlabel('label')
axs[0, 0].set_ylabel('label')
axs[0, 1].set_xlabel('label')
axs[0, 1].set_ylabel('label')
axs[0, 2].set_xlabel('label')
axs[0, 2].set_ylabel('label')
axs[1, 0].set_xlabel('label')
axs[1, 0].set_ylabel('label')
axs[1, 1].set_xlabel('label')
axs[1, 1].set_ylabel('label')
axs[1, 2].set_xlabel('label')
axs[1, 2].set_ylabel('label')
axs[0, 0].tick_params(axis='x', rotation=70)
axs[1, 1].tick_params(axis='x', rotation=70)
fig.align_xlabels([axs[0, 0], axs[0, 2]])
fig.align_ylabels([axs[0, 0], axs[1, 0]])
fig.align_ylabels([axs[0, 1], axs[1, 2]])

if __name__ == "__main__":
    plt.show()
