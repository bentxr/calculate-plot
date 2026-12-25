# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from cycler import cycler

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.figure(figsize=(7, 3))
plt.subplot(1, 3, 1)
plt.plot([1, 3, 2])
plt.rc('lines', lw=4, ls='--')
plt.plot([2, 1, 3])
plt.rcParams.update({'axes.facecolor': '0.9', 'axes.grid': True, 'font.size': 7, 'axes.prop_cycle': cycler(color=['m', 'y'])})
plt.subplot(1, 3, 2)
plt.plot([1, 2])
plt.plot([2, 1])
plt.title('new axes')
plt.rcdefaults()
plt.subplot(1, 3, 3)
plt.plot([1, 2])
plt.title('defaults')

if __name__ == "__main__":
    plt.show()
