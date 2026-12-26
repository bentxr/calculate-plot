# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 4, figsize=(13, 6))
a[0, 0].pcolormesh(['a', 'b', 'c'], ['x', 'y', 'z'], [[0, 1, 2], [3, 4, 5], [6, 7, 9]])
a[0, 1].pcolor(['a', 'b', 'c'], ['x', 'y', 'z'], [[1, 2], [3, 4]])
a[0, 2].contourf(['a', 'b', 'c'], ['x', 'y', 'z'], [[0, 1, 2], [3, 4, 5], [6, 7, 9]])
a[0, 3].contour(['a', 'b', 'c'], ['x', 'y', 'z'], [[0, 1, 2], [3, 4, 5], [6, 7, 9]], [2, 5])
a[1, 0].quiver(['a', 'b', 'c'], ['a', 'b', 'c'], [1, 1, 1], [1, 0, -1])
a[1, 1].barbs(['a', 'b', 'c'], ['a', 'b', 'c'], [10, 20, 30], [10, 0, -10])
a[1, 2].stairs([1, 2], ['a', 'b', 'c'])
a[1, 2].stackplot(['a', 'b', 'c'], [1, 1, 1], [1, 2, 1], alpha=0.4)
a[1, 3].imshow([[1, 2], [3, 4]], extent=('a', 'b', 0, 1))
a[1, 3].fill(['a', 'b', 'b'], [0, 1, 0], 'r')

if __name__ == "__main__":
    plt.show()
