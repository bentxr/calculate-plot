# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure()
a = fig.add_subplot(2, 2, 1, xticks=[], title='one', facecolor='lightyellow', aspect='equal')
a.plot([1, 2, 4])
b = fig.add_subplot(2, 2, 2, sharex=a, xlabel='x', yscale='log', ylim=(1, 1000))
b.plot([1, 10, 500])
d = fig.add_axes([0.1, 0.1, 0.35, 0.3], autoscalex_on=False, frameon=False, xlim=[0, 3], label='named')
d.plot([0, 1, 2, 3, 4], [1, 2, 1, 2, 1])
e = fig.add_subplot(2, 2, 4, projection='polar', facecolor='0.9', frame_on=True)
e.plot([1, 2, 3], [1, 2, 3])

if __name__ == "__main__":
    plt.show()
