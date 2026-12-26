# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(8, 3))
im = axs[0].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
im.set_cmap('plasma')
im.set_clim(1, 4)
im.set_interpolation('bilinear')
im.set_alpha(0.7)
fig.colorbar(im)
j = axs[1].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
j.set_data([[1, 2], [3, 9]])
j.set_extent([0, 4, 0, 2])
j.set_clim(0)
k = axs[2].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
k.set_data([[1, 2], [3, 9]])
k.autoscale()
k.set_zorder(-1)
k.set(interpolation='nearest', filterrad=3, cmap='gray')

if __name__ == "__main__":
    plt.show()
