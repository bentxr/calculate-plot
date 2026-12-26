# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'scatter.edgecolors': 'r',
    'scatter.marker': '^',
    'errorbar.capthick': 4.0,
    'errorbar.elinewidth': 3.0,
    'errorbar.capsize': 6.0,
})
fig, a = plt.subplots(1, 1)
a.scatter([1, 2, 3], [2, 1, 2], s=120)
a.errorbar([1, 2, 3], [3, 4, 3], yerr=0.5)

if __name__ == "__main__":
    plt.show()
