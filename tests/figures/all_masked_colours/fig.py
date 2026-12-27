# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3)
s1 = axs[0, 0].scatter([1, 2], [1, 2], c=[float('nan'), float('nan')])
fig.colorbar(s1, ax=axs[0, 0])
axs[0, 1].imshow([[float('nan'), float('nan')], [float('nan'), float('nan')]])
axs[0, 2].pcolormesh([[float('nan'), float('nan')], [float('nan'), float('nan')]])
axs[1, 0].quiver([1, 2], [1, 2], [1, 2], [1, 2], [float('nan'), float('nan')])
axs[1, 1].pcolor([[float('nan'), float('nan')], [float('nan'), float('nan')]])
axs[1, 2].pcolorfast([[float('nan'), float('nan')], [float('nan'), float('nan')]])

if __name__ == "__main__":
    plt.show()
