# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 2)
i1 = a[0, 0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b1 = fig.colorbar(i1, ax=a[0, 0])
b1.remove()
i2 = a[0, 1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=[a[0, 1], a[1, 1]])
b2.remove()
i3 = a[1, 0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(i3, ax=a[1, 0])
b4 = fig.colorbar(i3, ax=a[1, 0], location='left')
b4.remove()
i3.set_cmap('gray')

if __name__ == "__main__":
    plt.show()
