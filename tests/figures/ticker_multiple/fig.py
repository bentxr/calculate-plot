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
a = mticker.MultipleLocator(2)
b = mticker.MultipleLocator(0.5)
d = mticker.MultipleLocator(1.5, 0.25)
e = mticker.MultipleLocator(base=0.7, offset=-0.1)
axs[0].xaxis.set_major_locator(a)
axs[0].xaxis.set_minor_locator(b)
axs[0].yaxis.set_major_locator(d)
axs[1].yaxis.set_major_locator(e)
axs[1].set_xlim(5, 0)
f = mticker.MultipleLocator()
axs[1].xaxis.set_major_locator(f)
g = mticker.MultipleLocator(3)
axs[2].xaxis.set_major_locator(g)
g.set_params(base=0.8, offset=0.3)

if __name__ == "__main__":
    plt.show()
