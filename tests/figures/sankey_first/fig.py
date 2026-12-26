# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import sankey

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

s = sankey.Sankey(flows=[0.25, 0.15, 0.6, -0.2, -0.15, -0.05, -0.5, -0.1], labels=['', '', '', 'First', 'Second', 'Third', 'Fourth', 'Fifth'], orientations=[-1, 1, 0, 1, 1, 1, 0, -1])
d = s.finish()
plt.title('The default settings produce a diagram like this.')

if __name__ == "__main__":
    plt.show()
