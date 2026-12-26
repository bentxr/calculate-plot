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
axs[0].plot([0, 25, 100], [0, 0.4, 1])
axs[1].plot([0.001, 0.002, 0.0035], [-3, 2, 5])
axs[2].plot([1, 2, 3], [1, 2, 3])
a = mticker.PercentFormatter()
axs[0].xaxis.set_major_formatter(a)
b = mticker.PercentFormatter(1.0)
axs[0].yaxis.set_major_formatter(b)
d = mticker.PercentFormatter(xmax=1)
axs[1].xaxis.set_major_formatter(d)
e = mticker.PercentFormatter(5, 2, None)
axs[1].yaxis.set_major_formatter(e)
f = mticker.PercentFormatter(3, decimals=1, symbol=' pct')
axs[2].xaxis.set_major_formatter(f)
g = mticker.PercentFormatter(xmax=3, decimals=0, is_latex=True)
axs[2].yaxis.set_minor_formatter(g)
axs[2].minorticks_on()

if __name__ == "__main__":
    plt.show()
