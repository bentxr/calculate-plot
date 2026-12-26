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
fig, axs = plt.subplots(1, 3, figsize=(9, 3))
a = mticker.MultipleLocator(2, 0.75)
axs[0].xaxis.set_major_locator(a)
axs[0].plot([0.8, 3, 9.1], [1, 2, 3])
b = mticker.MultipleLocator(0.5, offset=-7.75)
axs[0].yaxis.set_major_locator(b)
axs[1].plot([1, 2, 3], [0.03, 50, 90])
l = mticker.LogLocator()
axs[1].yaxis.set_major_locator(l)
axs[1].set_ylim(-5, 200)
axs[2].plot([0, 1, 2], [40.2, 40.6, 41])
p = mticker.PercentFormatter()
axs[2].yaxis.set_major_formatter(p)
axs[2].set_ylim(40, 41)
q = mticker.PercentFormatter(1)
axs[2].xaxis.set_major_formatter(q)
axs[2].set_xlim(5, 5.01)

if __name__ == "__main__":
    plt.show()
