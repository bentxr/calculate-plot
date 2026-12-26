# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(subplot_kw={'projection': 'polar'})
ax.plot([0, 1, 2], [1, 2, 1.5])
ax.annotate('data', (1, 2), xytext=(2, 1), arrowprops={'arrowstyle': '->'})
ax.annotate('frac', (1, 2), xytext=(0.05, 0.05), textcoords='figure fraction', arrowprops={'facecolor': 'k', 'shrink': 0.05})

if __name__ == "__main__":
    plt.show()
