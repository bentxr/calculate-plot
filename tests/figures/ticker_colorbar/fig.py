# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(10, 2.8))
im0 = axs[0].imshow([[0, 0.2, 0.4], [0.5, 0.8, 1]])
im1 = axs[1].imshow([[0, 0.2, 0.4], [0.5, 0.8, 1]])
im2 = axs[2].imshow([[0, 0.2, 0.4], [0.5, 0.8, 1]])
a = mticker.MultipleLocator(0.15)
b = mticker.PercentFormatter(1)
fig.colorbar(im0, ax=axs[0], ticks=a, format=b)
fig.colorbar(im1, ax=axs[1], format=lambda x, pos: f'{10 * x:.1f}', orientation='horizontal')
d = mticker.MaxNLocator(3)
e = mticker.StrMethodFormatter('{x:.3f}')
fig.colorbar(im2, ax=axs[2], ticks=d, format=e)

if __name__ == "__main__":
    plt.show()
