# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.style.use('classic')
fig = plt.figure(figsize=[9, 6])
a0 = fig.add_subplot(2, 3, 1, projection='3d')
a0.plot([1.1, 2.3, 3.7], [1.2, 2.1, 3.3], [1, 2, 3])
a1 = fig.add_subplot(2, 3, 2, projection='3d')
a1.contour([1.1, 2.3, 3.7], [1.2, 2.1, 3.3], [[1, 2, 3], [2, 3, 4], [1, 5, 2]])
a2 = fig.add_subplot(2, 3, 3, projection='3d')
a2.scatter([2, -2.3, 4, -2.9, float('nan')], [1.4, -0.6, -2.9, 3, 1], [1.1, 2.2, 3.3, 1.7, 2])
a3 = fig.add_subplot(2, 3, 4, projection='3d')
a3.errorbar([1.2, 3.4], [1.3, 2.7], [1.1, 2.2], zerr=0.3)
a3.set_zscale('symlog')
a4 = fig.add_subplot(2, 3, 5, projection='3d')
a4.plot_surface([[1, 2, 3], [1, 2, 3], [1, 2, 3]], [[1, 1, 1], [2, 2, 2], [3, 3, 3]], np.array([[1, 2, 3], [2, 3, 4], [1, 5, 2]], dtype=np.float64), cmap='gray')
a5 = fig.add_subplot(2, 3, 6, projection='3d')
a5.bar3d([1.2, 3.4], [1.3, 2.7], [1.1, 2.2], 1, 1, 1.3)

if __name__ == "__main__":
    plt.show()
