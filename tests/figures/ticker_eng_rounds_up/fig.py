# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 3))
f = mticker.FixedLocator([999.9999, 1000.4, 500, 999999.9])
e = mticker.EngFormatter()
axs[0].xaxis.set_major_locator(f)
axs[0].xaxis.set_major_formatter(e)
axs[0].set_xscale('log')
axs[0].set_xlim(400, 2000000.0)
g = mticker.FixedLocator([999.6, 1000.4, 1001])
h = mticker.EngFormatter('V', places=0)
axs[1].yaxis.set_major_locator(g)
axs[1].yaxis.set_major_formatter(h)
axs[1].set_ylim(999, 1002)

if __name__ == "__main__":
    plt.show()
