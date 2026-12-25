# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(6, 5))
gs = fig.add_gridspec(2, 3)
a = fig.add_subplot(gs[0, 0])
b = fig.add_subplot(gs[1, 0])
a.plot([0, 1, 2], [1, 3, 2])
b.plot([0, 1, 2], [1, 3, 2])
a.set_subplotspec(gs[0, 1:])
b.set_subplotspec(gs[1, :])

if __name__ == "__main__":
    plt.show()
