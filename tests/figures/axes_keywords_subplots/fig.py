# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 2, sharex=True, subplot_kw={'facecolor': '0.95', 'xlabel': 'x', 'ylim': (0, 5), 'frameon': False})
a[0, 1].plot([1, 2, 3])
a[1, 0].plot([1, 6])

if __name__ == "__main__":
    plt.show()
