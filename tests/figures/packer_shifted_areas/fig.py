# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox
import matplotlib.patches as mpatches

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(4, 3))
d0 = offsetbox.DrawingArea(30, 20, 0, 4)
r0 = mpatches.Rectangle((0, 0), 12, 12, fc='C0')
d0.add_artist(r0)
d1 = offsetbox.DrawingArea(40, 20, 12, 4)
r1 = mpatches.Rectangle((0, 0), 12, 12, fc='C1')
d1.add_artist(r1)
d2 = offsetbox.DrawingArea(20, 20, 5, 4)
r2 = mpatches.Rectangle((0, 0), 12, 12, fc='C2')
d2.add_artist(r2)
h = offsetbox.HPacker(children=[d0, d1, d2], pad=2, sep=5)
b = offsetbox.AnchoredOffsetbox('center', child=h)
ax.add_artist(b)

if __name__ == "__main__":
    plt.show()
