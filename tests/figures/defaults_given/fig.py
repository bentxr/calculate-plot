# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, gridspec_kw=None)
axs[0].scatter([1, 2, 3], [3, 1, 2], marker=None, colorizer=None, plotnonfinite=False, c=[1, 2, 3])
axs[0].set_title('one', loc=None, pad=None, y=None)
axs[1].plot([1, 2])
axs[1].set_title('two', None, None, 9)
plt.title('three', loc=None)

if __name__ == "__main__":
    plt.show()
