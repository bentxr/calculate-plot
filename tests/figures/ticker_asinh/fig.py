# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 2.6))
axs[0].plot([-50, 0, 60], [1, 2, 3])
axs[1].plot([2, 30, 400], [1, 2, 3])
axs[2].plot([-3, 0, 90], [1, 2, 3])
a = mticker.AsinhLocator(linear_width=2.0)
axs[0].xaxis.set_major_locator(a)
b = mticker.AsinhLocator(1, base=0)
axs[1].xaxis.set_major_locator(b)
d = mticker.AsinhLocator(1, base=2, symthresh=0.5, numticks=7)
axs[2].xaxis.set_major_locator(d)
d.set_params(numticks=9)

if __name__ == "__main__":
    plt.show()
