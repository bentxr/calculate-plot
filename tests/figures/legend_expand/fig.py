# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].plot([0, 1, 2], [0, 1, 4], label='one')
axs[0, 0].plot([0, 1, 2], [3, 2, 1], label='second')
axs[0, 0].plot([0, 1, 2], [2, 2, 3], 'o', label='c')
axs[0, 0].legend(mode='expand', ncols=3, loc='upper left')
axs[0, 1].plot([0, 1, 2], [0, 1, 4], label='one')
axs[0, 1].plot([0, 1, 2], [3, 2, 1], label='second')
axs[0, 1].plot([0, 1, 2], [2, 2, 3], 'o', label='c')
axs[0, 1].legend(mode='expand', ncols=2, bbox_to_anchor=(0, 1.02, 1, 0.1), loc='lower left', borderaxespad=0, title='wide')
axs[1, 0].plot([0, 1, 2], [0, 1, 4], label='one')
axs[1, 0].plot([0, 1, 2], [3, 2, 1], label='second')
axs[1, 0].plot([0, 1, 2], [2, 2, 3], 'o', label='c')
axs[1, 0].legend(mode='expand')
axs[1, 1].plot([0, 1, 2], [0, 1, 4], label='one')
axs[1, 1].plot([0, 1, 2], [3, 2, 1], label='second')
axs[1, 1].plot([0, 1, 2], [2, 2, 3], 'o', label='c')
fig.legend(mode='expand', ncols=4, loc='lower center')

if __name__ == "__main__":
    plt.show()
