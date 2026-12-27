# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from mpl_toolkits.axes_grid1 import parasite_axes

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=[8, 6])
h0 = parasite_axes.host_subplot(2, 3, 1)
t0 = h0.twinx()
h0.text(0.5, 0.5, 'twinx', ha='center', va='center')
h1 = parasite_axes.host_subplot(2, 3, 2)
t1 = h1.twiny()
h1.text(0.5, 0.5, 'twiny', ha='center', va='center')
h2 = parasite_axes.host_subplot(2, 3, 3)
t2 = h2.twin()
h2.text(0.5, 0.5, 'twin', ha='center', va='center')
h3 = parasite_axes.host_subplot(2, 3, 4)
t3 = h3.twinx()
h3.text(0.5, 0.5, 'twinx', ha='center', va='center')
t3.remove()
h4 = parasite_axes.host_subplot(2, 3, 5)
t4 = h4.twiny()
h4.text(0.5, 0.5, 'twiny', ha='center', va='center')
t4.remove()
h5 = parasite_axes.host_subplot(2, 3, 6)
t5 = h5.twin()
h5.text(0.5, 0.5, 'twin', ha='center', va='center')
t5.remove()

if __name__ == "__main__":
    plt.show()
