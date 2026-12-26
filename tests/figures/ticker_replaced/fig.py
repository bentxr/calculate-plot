# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 4.6))
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
a = mticker.MultipleLocator(2)
b = mticker.FormatStrFormatter('%.2f')
axs[0, 0].xaxis.set_major_locator(a)
axs[0, 0].xaxis.set_major_formatter(b)
axs[0, 0].set_xticks([1, 2, 4])
axs[0, 1].xaxis.set_major_locator(a)
axs[0, 1].xaxis.set_major_formatter(b)
axs[0, 1].set_xscale('linear')
axs[0, 2].yaxis.set_major_locator(a)
axs[0, 2].set_yticklabels(['p', 'q', 'r', 's'])
axs[1, 0].set_yticks([1, 2], ['one', 'two'])
axs[1, 0].yaxis.set_major_formatter(b)
axs[1, 0].set_xticks([1, 2], ['one', 'two'])
d = mticker.AutoLocator()
axs[1, 0].xaxis.set_major_locator(d)
axs[1, 1].xaxis.set_minor_locator(a)
axs[1, 1].minorticks_off()
a3 = mticker.MultipleLocator(0.5)
axs[1, 1].yaxis.set_minor_locator(a3)
axs[1, 1].minorticks_on()
g = axs[1, 2].xaxis.get_major_locator()
g.set_params(nbins=3)
s = mticker.ScalarFormatter()
axs[1, 2].yaxis.set_major_formatter(s)
axs[1, 2].ticklabel_format(axis='y', style='sci', scilimits=(0, 0))

if __name__ == "__main__":
    plt.show()
