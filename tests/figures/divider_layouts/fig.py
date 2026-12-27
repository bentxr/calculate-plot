# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, layout='tight')
im = axs[0].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3]])
axs[1].imshow([[0, 3, 6, 9, 1, 4], [7, 10, 2, 5, 8, 0], [3, 6, 9, 1, 4, 7], [10, 2, 5, 8, 0, 3]], origin='lower')
d0 = axes_grid1.make_axes_locatable(axs[0])
d1 = axes_grid1.make_axes_locatable(axs[1])
c0 = d0.append_axes('bottom', size='8%', pad=0.35)
c1 = d1.append_axes('left', size='30%', pad='12%')
fig.colorbar(im, cax=c0, orientation='horizontal')

if __name__ == "__main__":
    plt.show()
