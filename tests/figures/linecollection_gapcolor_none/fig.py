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
a = mcoll.LineCollection([[[0, 0], [1, 0.5]], [[1, 0], [2, 0.5]]], gapcolor='none', linestyles='--', linewidths=6, colors=['r', 'k'])
ax.add_collection(a)
b = mcoll.LineCollection([[[0, 1], [1, 1.5]], [[1, 1], [2, 1.5]]], gapcolor=['none'], linestyles='--', linewidths=6, colors=['r', 'k'])
ax.add_collection(b)
c = mcoll.LineCollection([[[0, 2], [1, 2.5]], [[1, 2], [2, 2.5]]], gapcolor=['none', 'c'], linestyles=':', linewidths=6, colors=['r', 'k'])
ax.add_collection(c)
d = mcoll.LineCollection([[[0, 3], [1, 3.5]], [[1, 3], [2, 3.5]]], gapcolor='None', linestyles='-', linewidths=6, colors=['r', 'k'])
ax.add_collection(d)
ax.autoscale_view()

if __name__ == "__main__":
    plt.show()
