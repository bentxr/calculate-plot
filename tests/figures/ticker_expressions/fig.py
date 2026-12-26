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
axs[0].plot([0, 1, 2], [0.5, 1.5, 2])
axs[0].yaxis.set_major_formatter(lambda x, pos: f'{x*2} at {pos}')
i = mticker.FixedLocator([0, 1, 2])
axs[0].xaxis.set_major_locator(i)
axs[0].xaxis.set_major_formatter(lambda x, pos: f'{x*2:.1f} {x}')
axs[1].plot([0, 1, 2])
axs[1].yaxis.set_major_formatter(lambda x, pos: f'{x/3:.2e}')

if __name__ == "__main__":
    plt.show()
