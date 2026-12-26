# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import sankey
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    '_internal.classic_mode': True,
})
fig, ax = plt.subplots()
s = sankey.Sankey(ax)
s.add('x', np.array([0.5, 0.5, -1.0], dtype=np.float64), -1, rotation=None)
s.finish()

if __name__ == "__main__":
    plt.show()
