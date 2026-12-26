# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.collections as mcoll

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
k = mcoll.PolyCollection([[(0.89, -0.09), (-2.53, 1.12), (2.18, 0.58), (-1.27, 1.45)]], label='dashed', linestyle='--', edgecolors='r', linewidths=2)
ax.add_collection(k)
ax.fill_between([0, 1, 2], [1, 2, 1], label='filled', linestyle=(1, [4, 2]), edgecolor='k')
ax.autoscale_view()
ax.legend()

if __name__ == "__main__":
    plt.show()
