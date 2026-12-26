# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, sharex=True, figsize=(8, 4))
axs[0].errorbar([4, 5], [1, 2], yerr=0.3)
axs[0].fill_between([1, 2], [3, 4])
axs[1].plot(['a', 'b'], [1, 2])

if __name__ == "__main__":
    plt.show()
