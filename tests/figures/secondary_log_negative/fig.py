# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7.0, 3.0))
axs[0].loglog()
axs[0].secondary_xaxis(0.5, functions=(lambda x: -x, lambda x: -x))
axs[1].loglog([1, 100], [1, 50])
axs[1].secondary_xaxis('top', functions=(lambda x: 2*x, lambda x: x/2))

if __name__ == "__main__":
    plt.show()
