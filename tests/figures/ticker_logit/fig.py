# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
axs[0].plot([0, 1, 2, 3], [0.01, 0.3, 0.8, 0.995])
axs[1].plot([0, 1, 2, 3], [0.01, 0.3, 0.8, 0.995])
axs[0].set_yscale('logit')
axs[1].set_yscale('logit')
a = mticker.LogitLocator()
axs[0].yaxis.set_major_locator(a)
b = mticker.LogitFormatter(use_overline=True)
axs[0].yaxis.set_major_formatter(b)
d = mticker.LogitLocator(minor=True)
axs[0].yaxis.set_minor_locator(d)
e = mticker.LogitFormatter(minor=True, minor_threshold=5, minor_number=3)
axs[0].yaxis.set_minor_formatter(e)
f = mticker.LogitFormatter(one_half='0.5')
axs[1].yaxis.set_major_formatter(f)
n = mticker.NullLocator()
axs[1].yaxis.set_minor_locator(n)

if __name__ == "__main__":
    plt.show()
