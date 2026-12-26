# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'axes.grid': True,
    'axes.grid.which': 'both',
    'xtick.minor.visible': True,
    'ytick.minor.visible': True,
    'grid.major.alpha': 0.7,
    'grid.major.color': 'r',
    'grid.major.linestyle': '--',
    'grid.major.linewidth': 2.0,
    'grid.minor.alpha': 0.4,
    'grid.minor.color': 'b',
    'grid.minor.linestyle': ':',
    'grid.minor.linewidth': 1.5,
})
fig, a = plt.subplots(1, 1)
a.plot([1, 3, 2])

if __name__ == "__main__":
    plt.show()
