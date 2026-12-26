# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3)
v = plt.get_cmap('viridis', 5)
a[0, 0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=v)
p = plt.get_cmap('plasma')
p2 = p.with_extremes(bad='g', under='c', over='r')
a[0, 1].imshow(np.array([[0, 1, 2], [3, float('nan'), 5], [6, 7, 8]], dtype=np.float64), cmap=p2, vmin=1, vmax=7)
p3 = p2.with_alpha(0.4)
a[0, 2].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=p3)
d = plt.get_cmap()
d2 = d.copy()
d2.set_bad('r', 0.5)
d2.set_under('y')
d2.set_over(color='b')
a[1, 0].imshow(np.array([[0, 1, 2], [3, float('nan'), 5], [6, 7, 8]], dtype=np.float64), cmap=d2, vmin=1, vmax=7)
p5 = p2.reversed()
a[1, 1].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=p5, vmin=2, vmax=8)
p6 = p3.resampled(3)
a[1, 2].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3], [6, 9, 1, 4, 7, 10]], cmap=p6)

if __name__ == "__main__":
    plt.show()
