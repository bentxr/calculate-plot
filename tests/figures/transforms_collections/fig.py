# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(11, 7))
t = mtransforms.Affine2D()
t.rotate(0.3)
t.scale(2)
axs[0, 0].scatter([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4], transform=t + axs[0, 0].transData)
axs[0, 0].scatter([0.1, 0.9], [0.5, 0.5], transform=axs[0, 0].transAxes, c='r')
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
tx = axs[0, 1].get_xaxis_transform()
ty = axs[0, 1].get_yaxis_transform()
axs[0, 1].vlines([1, 2], 0, [0.5, 1], transform=tx, color='r')
axs[0, 1].hlines([1, 2], 0, [0.5, 1], transform=ty, color='g')
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
tz = axs[0, 2].get_xaxis_transform()
axs[0, 2].fill_between([1, 2, 3], 0, 1, transform=tz, alpha=0.4)
axs[1, 0].contourf([[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[1, 0].transData)
axs[1, 0].contour([[0, 1, 2], [3, 4, 5], [6, 7, 8]], colors='k', transform=t + axs[1, 0].transData)
axs[1, 1].quiver([0.2, 0.5], [0.2, 0.5], [1, 2], [1, 0], transform=axs[1, 1].transAxes)
axs[1, 2].pcolor([[0, 1, 2], [3, 4, 5], [6, 7, 8]], transform=t + axs[1, 2].transData)

if __name__ == "__main__":
    plt.show()
