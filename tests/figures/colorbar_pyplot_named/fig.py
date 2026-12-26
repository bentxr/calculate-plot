# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
cbar = plt.colorbar()
cbar.set_label("pyplot's")
cbar.ax.set_ylabel('again', rotation=270, labelpad=12)
cbar.ax.set_yticks([0, 12], ['min', 'max'])

if __name__ == "__main__":
    plt.show()
