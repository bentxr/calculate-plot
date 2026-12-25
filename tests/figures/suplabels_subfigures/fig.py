# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(8, 4), layout='constrained')
sf = fig.subfigures(1, 2)
fig.supxlabel('of the figure')
a = sf[0].subplots(2, 1)
b = sf[1].subplots(1, 2)
a[0].plot([1, 2, 5], [1000, 20000, 3])
a[1].plot([1, 2, 5], [1, 3, 2])
b[0].plot([1, 2, 5], [1, 3, 2])
b[1].plot([1, 2, 5], [1, 3, 2])
sf[0].supxlabel('left x')
sf[0].supylabel('left y')
sf[1].supylabel('right y', color='b')
a[0].set_ylabel('y')
a[1].set_ylabel('y')
sf[0].align_ylabels()
sf[1].align_labels(b)
b[0].set_xlabel('x')
b[1].set_xlabel('x')
b[1].tick_params(axis='x', rotation=60)

if __name__ == "__main__":
    plt.show()
