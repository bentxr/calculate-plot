# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(7, 4.6), sharex=True, sharey='row')
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
a = mticker.MultipleLocator(1.5)
axs[0, 1].xaxis.set_major_locator(a)
b = mticker.PercentFormatter(5)
axs[1, 0].xaxis.set_major_formatter(b)
d = mticker.MultipleLocator(0.75)
axs[1, 1].yaxis.set_minor_locator(d)
axs[0, 0].set_xlim(1, 4)
e = mticker.LinearLocator(4)
axs[0, 0].yaxis.set_major_locator(e)
axs[1, 0].yaxis.set_major_locator(e)
axs[1, 0].set_ylim(0, 3)

if __name__ == "__main__":
    plt.show()
