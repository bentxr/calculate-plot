# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 6))
axs[0].bar([1, 2, 3], [3, 1, 2], yerr=[0.2, 0.3, 0.4], error_kw={'elinewidth': 3, 'capthick': 2, 'ecolor': 'red', 'capsize': 5})
axs[1].barh([1, 2, 3], [3, 1, 2], xerr=0.3, ecolor='g', zorder=3, error_kw={'lolims': True, 'xlolims': True, 'zorder': 5})

if __name__ == "__main__":
    plt.show()
