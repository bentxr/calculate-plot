# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, sharex=True)
cs1 = axs[0, 0].contour([[0.0, 0.7833, 0.9738, 0.4274, -0.4425, -0.9775, -0.7728, 0.0168], [0.0, 0.5991, 0.7448, 0.3269, -0.3385, -0.7477, -0.591, 0.0129], [0.0, 0.1331, 0.1655, 0.0726, -0.0752, -0.1661, -0.1313, 0.0029], [-0.0, -0.3955, -0.4916, -0.2158, 0.2234, 0.4935, 0.3901, -0.0085]])
coll2 = mcoll.PolyCollection([[(-2.2, -0.38), (0.84, -2.58), (-2.86, -2.83), (2.46, 2.21)]])
axs[0, 0].add_collection(coll2)
axs[0, 1].bar(['three'], [3.939])

if __name__ == "__main__":
    plt.show()
