# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(7, 4.6))
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
a = mticker.LinearLocator(7)
axs[0, 0].xaxis.set_major_locator(a)
z = mticker.LinearLocator(numticks=0)
axs[0, 0].yaxis.set_major_locator(z)
b = mticker.FixedLocator([0, 1, 2, 3, 4, 5], nbins=3)
axs[0, 1].xaxis.set_major_locator(b)
b2 = mticker.FixedLocator([1.5, 2.5])
axs[0, 1].yaxis.set_minor_locator(b2)
d = mticker.IndexLocator(2, 0.5)
axs[1, 0].xaxis.set_major_locator(d)
d2 = mticker.IndexLocator(base=0.1, offset=0)
axs[1, 0].yaxis.set_minor_locator(d2)
n = mticker.NullLocator()
axs[1, 1].xaxis.set_major_locator(n)
m = mticker.AutoLocator()
axs[1, 1].yaxis.set_major_locator(m)

if __name__ == "__main__":
    plt.show()
