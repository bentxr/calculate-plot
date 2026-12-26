# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'boxplot.showbox': False,
    'boxplot.showcaps': False,
    'boxplot.showfliers': False,
})
fig, a = plt.subplots(1, 1)
a.boxplot([[1, 2, 3, 3.5, 4, 12], [2, 3, 5, 6, 6.5, -4], [1, 4, 4.2, 5, 7, 9]])

if __name__ == "__main__":
    plt.show()
