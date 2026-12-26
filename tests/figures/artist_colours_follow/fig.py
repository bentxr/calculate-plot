# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(10, 3))
im = axs[0].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
fig.colorbar(im)
im.set_clim(vmin=1, vmax=5)
im.set_cmap('magma')
im.set_alpha(0.5)
im.set_clim(0, 6)
cf = axs[1].contourf([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
cs = axs[1].contour([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], colors='k')
cs.clabel()
cs.set_linewidth(3)
cs.set_linestyle('--')
cf.set_cmap('cool')
fig.colorbar(cf)
q = axs[2].pcolormesh([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
q.set_norm('symlog')
q.set_array([[1, 2, 3, 4], [5, 6, 7, 8], [9, 10, 11, 12]])
s = axs[2].scatter([1, 2], [1, 2])
s.set_array([1, 2])
fig.colorbar(s)
h = axs[2].hlines([0.5], 0, 2)
h.set_segments([[[0, 0], [1, 1], [2, 0]], [[1, 2], [3, 2]]])

if __name__ == "__main__":
    plt.show()
