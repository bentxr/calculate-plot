# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3)
cm = colors.ListedColormap([(1, 0, 0, 0.2), (0, 1, 0, 1), (0, 0, 1, 0.6)])
axs[0].pcolormesh([[0.236, 0.103, 0.396, 0.155, 0.067], [0.402, 0.918, 0.8, 0.765, 0.222], [0.537, 0.277, 0.173, 0.106, 0.214], [0.927, 0.829, 0.807, 0.8, 0.193]], shading='gouraud', cmap=cm)
axs[1].pcolormesh([[0.508, 0.414, 0.599], [0.431, 0.161, 0.305], [0.813, 0.043, 0.046]], shading='gouraud', cmap=cm)
axs[1].plot([0, 2], [0, 2])
axs[2].pcolormesh([[0.626, 0.28, 0.535, 0.471], [0.343, 0.997, 0.196, 0.413], [0.203, 0.633, 0.276, 0.356]], shading='gouraud', cmap=cm)
axs[2].tripcolor([0, 1, 0, 1], [3, 3, 4, 4], [1, 2, 3, 4], shading='gouraud', cmap=cm)

if __name__ == "__main__":
    plt.show()
