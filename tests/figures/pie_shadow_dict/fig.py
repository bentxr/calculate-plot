# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
axs[0].pie([1, 2, 3], shadow={'ox': -0.04, 'edgecolor': 'none', 'shade': 0.9})
axs[1].pie([1, 2, 3], shadow={'ox': 0.05, 'oy': 0.1, 'facecolor': 'green', 'alpha': 0.8, 'lw': 3})
axs[2].pie([1, 2, 3], shadow={})

if __name__ == "__main__":
    plt.show()
