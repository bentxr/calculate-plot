# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3)
s = colors.LinearSegmentedColormap('seg', {'red': [(0, 0, 0), (0.5, 1, 0.7), (1, 1, 1)], 'green': [(0, 0, 0), (0.25, 0, 0), (1, 1, 1)], 'blue': [(0, 0, 1), (1, 0, 0)], 'alpha': [(0, 1, 1), (1, 0.3, 0.3)]})
a[0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=s)
s2 = colors.LinearSegmentedColormap('seg', {'red': [(0, 0, 0), (0.5, 1, 0.7), (1, 1, 1)], 'green': [(0, 0, 0), (0.25, 0, 0), (1, 1, 1)], 'blue': [(0, 0, 1), (1, 0, 0)], 'alpha': [(0, 1, 1), (1, 0.3, 0.3)]}, 16, gamma=0.5, over='lime')
a[1].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=s2, vmax=8)
s3 = s2.reversed(name='back')
s4 = s3.resampled(5)
a[2].pcolor([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=s4, vmin=1)

if __name__ == "__main__":
    plt.show()
