# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import sankey

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 2)
s = sankey.Sankey(a[0], radius=0, head_angle=0, tolerance=0.2)
s.add(flows=[1, 0.1, -0.5, -0.3, -0.3], orientations=[1, 0, -1, 1, 0], pathlengths=0.5, edgecolor='r')
s.finish()
t = sankey.Sankey(a[1], 1.0, 'u', '%.2e', 0.3, 0.05)
t.add()
t.add('P', [1, -1], 0, ['in', 'out'], 2.0, 0.1, 0, (1, 0), 45, ls='--')
t.finish()

if __name__ == "__main__":
    plt.show()
