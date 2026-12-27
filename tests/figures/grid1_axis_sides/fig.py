# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axes_grid1
from mpl_toolkits.axes_grid1 import parasite_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[7, 3])
host = parasite_axes.host_subplot(121, figure=fig)
p = host.twinx()
host.plot([0, 1, 2], [0, 1, 2])
p.plot([0, 1, 2], [0, 3, 2], color='C1')
host.axis["left"].label.set_color('C0')
host.axis["left"].set_label('left')
host.axis["bottom"].toggle(ticklabels=False)
host.axis["top"].toggle(all=True, label=False)
p.axis["right"].toggle(all=True)
p.axis["right"].label.set_text('right')
p.axis["right"].line.set_color('C1')
g = axes_grid1.ImageGrid(fig, 122, (1, 2), axes_pad=0.1)
g[0].imshow([[1, 2], [3, 4]])
g[1].imshow([[4, 2], [3, 4]])
g[0].axis["top"].set_visible(False)
g[0].axis["left", "bottom"].set_visible(False)
g[1].axis[:].toggle(all=False)

if __name__ == "__main__":
    plt.show()
