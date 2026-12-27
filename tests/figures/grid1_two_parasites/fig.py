# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import parasite_axes
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'savefig.bbox': 'tight',
})
fig = plt.figure()
h = parasite_axes.host_subplot(111, figure=fig, axes_class=axisartist.Axes)
h.imshow([[1, 2, 3], [4, 5, 6]])
p = h.twiny()
p.plot([-4, 2, 4], [-3, 1, 2])
p.set_ylim(-1, 1.9)
p.axis["left"].toggle(all=True)
q = h.twiny()
q.plot([-4, 0, 5], [4, 3, -3], color='g')
q.axis["bottom"].toggle(all=False)

if __name__ == "__main__":
    plt.show()
