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
axs[0, 0].legend(shadow={'ox': 6, 'oy': -5, 'shade': 0.2})
axs[0, 1].plot([0, 1, 2], [0, 1, 4], label='one')
axs[0, 1].plot([0, 1, 2], [3, 2, 1], label='second')
axs[0, 1].plot([0, 1, 2], [2, 2, 3], 'o', label='c')
axs[0, 1].legend(shadow={'color': 'red', 'alpha': 0.9}, handleheight=3)
axs[1, 0].fill_between([0, 1, 2], [0, 1, 1], label='area')
axs[1, 0].legend(handleheight=0.4, shadow={})
axs[1, 1].bar([1, 2], [2, 3], label='bars')
axs[1, 1].legend(handleheight=2.5, shadow=True)

if __name__ == "__main__":
    plt.show()
