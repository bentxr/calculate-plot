# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.transforms as mtransforms
from mpl_toolkits.axes_grid1 import parasite_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(layout='tight')
h = parasite_axes.host_subplot(1, 2, 1)
t = mtransforms.Affine2D()
t.scale(2, 0.5)
p = h.twin(t)
h.plot([0, 4], [1, 9])
p.plot([1, 1.5], [4, 12], 'r--')
h.set_xlim(0, 6)
p.set_ylabel('scaled')
p.set_xlabel('above')
b = fig.add_subplot(1, 2, 2)

if __name__ == "__main__":
    plt.show()
