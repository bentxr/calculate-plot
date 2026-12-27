# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits import axisartist

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[8, 6])
a0 = fig.add_subplot(2, 2, 1, axes_class=axisartist.Axes, xlim=[0, 1200], ylim=[-3, 40])
a0.axis["left"].toggle(ticklabels=True)
a0.axis["left"].major_ticklabels.set_ha('left')
a0.axis["right"].toggle(ticklabels=True)
a0.axis["right"].major_ticklabels.set_ha('left')
a0.axis["bottom"].toggle(ticklabels=True)
a0.axis["bottom"].major_ticklabels.set_va('bottom')
a0.axis["top"].toggle(ticklabels=True)
a0.axis["top"].major_ticklabels.set_va('bottom')
a1 = fig.add_subplot(2, 2, 2, axes_class=axisartist.Axes, xlim=[0, 1200], ylim=[-3, 40])
a1.axis["left"].toggle(ticklabels=True)
a1.axis["left"].major_ticklabels.set_ha('center')
a1.axis["right"].toggle(ticklabels=True)
a1.axis["right"].major_ticklabels.set_ha('center')
a1.axis["bottom"].toggle(ticklabels=True)
a1.axis["bottom"].major_ticklabels.set_va('center')
a1.axis["top"].toggle(ticklabels=True)
a1.axis["top"].major_ticklabels.set_va('center')
a2 = fig.add_subplot(2, 2, 3, axes_class=axisartist.Axes, xlim=[0, 1200], ylim=[-3, 40])
a2.axis["left"].toggle(ticklabels=True)
a2.axis["left"].major_ticklabels.set_ha('right')
a2.axis["right"].toggle(ticklabels=True)
a2.axis["right"].major_ticklabels.set_ha('right')
a2.axis["bottom"].toggle(ticklabels=True)
a2.axis["bottom"].major_ticklabels.set_va('top')
a2.axis["top"].toggle(ticklabels=True)
a2.axis["top"].major_ticklabels.set_va('top')
a3 = fig.add_subplot(2, 2, 4, axes_class=axisartist.Axes, xlim=[0, 1200], ylim=[-3, 40])
a3.axis["left"].toggle(ticklabels=True)
a3.axis["left"].major_ticklabels.set_ha('left')
a3.axis["left"].major_ticklabels.set_rotation(40)
a3.axis["right"].toggle(ticklabels=True)
a3.axis["right"].major_ticklabels.set_ha('left')
a3.axis["right"].major_ticklabels.set_rotation(40)
a3.axis["bottom"].toggle(ticklabels=True)
a3.axis["bottom"].major_ticklabels.set_va('baseline')
a3.axis["bottom"].major_ticklabels.set_rotation(40)
a3.axis["top"].toggle(ticklabels=True)
a3.axis["top"].major_ticklabels.set_va('baseline')
a3.axis["top"].major_ticklabels.set_rotation(40)

if __name__ == "__main__":
    plt.show()
