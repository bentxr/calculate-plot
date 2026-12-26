# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, m = plt.subplot_mosaic('AB', subplot_kw={'xticks': []}, per_subplot_kw={'B': {'yscale': 'log', 'facecolor': 'y'}})
m['A'].plot([1, 2])
m['B'].plot([1, 20])

if __name__ == "__main__":
    plt.show()
