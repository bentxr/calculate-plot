# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.subplot(1, 2, 1, yticks=[0, 1, 3], ylabel='y')
plt.plot([1, 2, 3])
plt.axes((0.6, 0.2, 0.3, 0.6), facecolor='c', box_aspect=1)
plt.plot([3, 2, 1])

if __name__ == "__main__":
    plt.show()
