# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 1, sharey='col')
axs[0].hlines([1.976099009566724], -4.234890206313636, -1.702)
axs[1].barh(['two'], [4.234])

if __name__ == "__main__":
    plt.show()
