# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({'axes.autolimit_mode': 'round_numbers'})
fig, axs = plt.subplots(1, 3, figsize=(9, 2.6))
a = mticker.MultipleLocator(2.5, 0.5)
axs[0].xaxis.set_major_locator(a)
axs[0].plot([0.7, 1, 4.2], [1, 2, 3.3])
b = mticker.LinearLocator(5)
axs[1].yaxis.set_major_locator(b)
axs[1].plot([0.7, 1, 4.2], [1.13, 2, 3.37])
d = mticker.LinearLocator()
axs[2].yaxis.set_major_locator(d)
axs[2].plot([0.7, 1, 4.2], [113, 200, 337])

if __name__ == "__main__":
    plt.show()
