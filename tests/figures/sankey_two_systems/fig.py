# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import sankey

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
s = sankey.Sankey(ax, unit=None)
s.add(flows=[0.25, 0.15, 0.6, -0.1, -0.05, -0.25, -0.15, -0.1, -0.35], label='one', orientations=[-1, 1, 0, 1, 1, 1, -1, -1, 0])
s.add(flows=[-0.25, 0.15, 0.1], label='two', orientations=[-1, -1, -1], prior=0, connect=(0, 0), labels=['a', None, 'c'])
d = s.finish()
d[-1].patch.set_hatch('/')
s.diagrams[0].texts[0].set_text('named')
ax.legend()

if __name__ == "__main__":
    plt.show()
