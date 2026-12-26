# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(subplot_kw={'projection': 'polar'})
ax.errorbar([0.5, 1, 1.5, 2, 2.5, 3], [2, 1, 3, 2.5, 4, 3], xerr=0.1, yerr=0.4, capsize=4, uplims=[True, False, True, False, True, False], xlolims=[False, True, False, False, True, False], fmt='o')
ax.errorbar([0.5, 1, 1.5, 2, 2.5, 3], [5, 4, 6, 5.5, 7, 6], yerr=0.4, capsize=3, errorevery=2)

if __name__ == "__main__":
    plt.show()
