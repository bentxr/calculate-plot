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
axs[0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
a = mticker.MaxNLocator(4)
axs[0].xaxis.set_major_locator(a)
b = mticker.MaxNLocator(nbins=6, steps=[1, 3, 10], prune='both')
axs[0].yaxis.set_major_locator(b)
d = mticker.AutoMinorLocator(3)
axs[0].xaxis.set_minor_locator(d)
e = mticker.AutoMinorLocator()
axs[0].yaxis.set_minor_locator(e)
f = mticker.MaxNLocator(integer=True, min_n_ticks=1)
axs[1].yaxis.set_major_locator(f)
g = mticker.MaxNLocator('auto', symmetric=True)
axs[1].xaxis.set_major_locator(g)
h = mticker.MaxNLocator(3)
axs[2].yaxis.set_minor_locator(h)
k = mticker.AutoMinorLocator(2)
axs[2].xaxis.set_minor_locator(k)
axs[1].locator_params(axis='y', nbins=3)
a.set_params(nbins=8, prune='lower')

if __name__ == "__main__":
    plt.show()
