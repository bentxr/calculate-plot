# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(8, 6))
gs = fig.add_gridspec(3, 3, width_ratios=[1, 2, 1])
a = fig.add_subfigure(gs[0, 0], facecolor='pink')
b = fig.add_subfigure(gs[0:2, 1], edgecolor='r', linewidth=4)
c = fig.add_subfigure(subplotspec=gs[2, 1:3], frameon=False, facecolor='y')
p = a.add_subplot()
p.plot([1, 3, 2])
q = b.subplots(2, 1)
q[1].plot([1, 2])
b.suptitle('b')
c.add_subplot()
inner = b.add_gridspec(1, 2)
d = fig.add_subfigure(gs[1:, 0])
e = d.add_gridspec(2, 2)
d.add_subfigure(e[:, 1], facecolor='c')

if __name__ == "__main__":
    plt.show()
