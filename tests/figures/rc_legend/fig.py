# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'legend.borderaxespad': 2.0,
    'legend.borderpad': 1.5,
    'legend.columnspacing': 4.0,
    'legend.handlelength': 4.0,
    'legend.handletextpad': 2.0,
    'legend.labelspacing': 1.5,
    'legend.linewidth': 3.0,
})
fig, a = plt.subplots(1, 2)
a[0].plot([1, 2], label='one')
a[0].plot([2, 1], label='two')
a[0].plot([2, 2], label='three')
a[0].legend(ncols=2)

if __name__ == "__main__":
    plt.show()
