# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 4, figsize=(12, 3))
l0 = mticker.AsinhLocator(1.0)
axs[0].yaxis.set_major_locator(l0)
axs[0].set_ylim(-10, 10.5)
l1 = mticker.AsinhLocator(1.0)
axs[1].yaxis.set_major_locator(l1)
axs[1].set_ylim(-10, 14)
l2 = mticker.AsinhLocator(1.0)
axs[2].yaxis.set_major_locator(l2)
axs[2].set_ylim(-0.5, 0.45)
l3 = mticker.AsinhLocator(1.0)
axs[3].yaxis.set_major_locator(l3)
axs[3].set_ylim(-300, 290)

if __name__ == "__main__":
    plt.show()
