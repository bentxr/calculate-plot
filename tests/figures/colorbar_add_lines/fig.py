# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(9, 3))
f1 = a[0].contourf([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
l1 = a[0].contour([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]], levels=[2, 5, 8], colors=['r', 'w', 'k'], linewidths=[1, 2, 3])
b1 = fig.colorbar(f1, ax=a[0])
b1.add_lines(l1)
i2 = a[1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=a[1], orientation='horizontal')
b2.add_lines([3, 7, 99], ['r', 'g', 'b'], [1, 4, 1])
i3 = a[2].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(i3, ax=a[2])
l3 = a[2].contour([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3.add_lines(l3)
b3.add_lines([6], ['w'], [2], erase=False)

if __name__ == "__main__":
    plt.show()
