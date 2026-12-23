# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(4.0, 3.0))
ax.stackplot([0, 1, 2], [1.0, 2.0, 1.5], [2.0, 1.0, 1.5], hatch=['/', 'x'], labels=['a', 'b'])
ax.fill_between([0, 1, 2], [-1.0, -2.0, -1.0], hatch='/', label='c')
ax.legend()

if __name__ == "__main__":
    plt.show()
