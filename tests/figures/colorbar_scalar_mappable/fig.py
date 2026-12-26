# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib as mpl
import matplotlib.pyplot as plt
from matplotlib import colors

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

n = colors.Normalize(0, 10)
a = mpl.cm.ScalarMappable(n, 'plasma')
b = mpl.cm.ScalarMappable()
c = mpl.cm.ScalarMappable(norm='log', cmap='gray')
fig, axs = plt.subplots(2, 2, figsize=(8, 6))
axs[0, 0].plot([1, 2, 3])
fig.colorbar(a, ax=axs[0, 0], label='value')
b.set_array([])
fig.colorbar(b, ax=axs[0, 1], orientation='horizontal')
b.set_clim(-1, 3)
b.set_cmap('magma')
c.set_array([2, 5, 300])
fig.colorbar(c, ax=[axs[1, 0], axs[1, 1]])
c.autoscale()

if __name__ == "__main__":
    plt.show()
