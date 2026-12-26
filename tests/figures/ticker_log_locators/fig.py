# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(7, 4.8))
axs[0, 0].plot([1, 10, 100, 1000], [2, 30, 500, 70000])
axs[0, 1].plot([1, 10, 100, 1000], [2, 30, 500, 70000])
axs[1, 0].plot([1, 10, 100, 1000], [2, 30, 500, 70000])
axs[0, 0].set_yscale('log')
a = mticker.LogLocator(base=10, subs=[1, 2, 5])
axs[0, 0].yaxis.set_major_locator(a)
axs[0, 1].set_xscale('log')
axs[0, 1].set_yscale('log')
b = mticker.LogLocator(10, 'all', numticks=4)
axs[0, 1].yaxis.set_minor_locator(b)
d = mticker.LogLocator(2)
axs[0, 1].xaxis.set_major_locator(d)
nf = mticker.NullFormatter()
axs[0, 1].xaxis.set_minor_formatter(nf)
e = mticker.LogLocator(base=100, numticks=12)
axs[1, 0].yaxis.set_major_locator(e)
axs[1, 1].plot([-100, -1, 0, 1, 1000], [-8, -3, 0, 3, 80])
axs[1, 1].set_xscale('symlog', linthresh=2)
s = mticker.SymmetricalLogLocator(base=10, linthresh=2, subs=[1, 5])
axs[1, 1].xaxis.set_major_locator(s)
h = mticker.AsinhLocator(1.5)
axs[1, 1].yaxis.set_major_locator(h)
h2 = mticker.AsinhLocator(1.0, numticks=5, subs=[2, 5])
axs[1, 1].yaxis.set_minor_locator(h2)

if __name__ == "__main__":
    plt.show()
