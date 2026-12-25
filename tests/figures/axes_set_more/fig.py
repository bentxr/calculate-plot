# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
ax.plot([0, 1, 2], [1, 3, 2])
ax.set(facecolor='0.9', box_aspect=0.7, anchor='W', axisbelow=True, xbound=(0, 3), yinverted=True, xticks=[0, 1, 2], xticklabels=['a', 'b', 'c'])
ax.grid(True)

if __name__ == "__main__":
    plt.show()
