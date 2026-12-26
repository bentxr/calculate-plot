# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

ax = plt.subplot(1, 2, 1, projection='polar')
ax.plot([0, 1, 2, 3], [1, 2, 3, 4])
a = mticker.MultipleLocator(1.5)
ax.yaxis.set_major_locator(a)
b = mticker.StrMethodFormatter('{x:.2f}')
ax.xaxis.set_major_formatter(b)
ax.yaxis.set_major_formatter(b)
ax2 = plt.subplot(1, 2, 2)
d = mticker.MultipleLocator(2)
ax2.xaxis.set_major_locator(d)
e = mticker.FormatStrFormatter('%.1f')
ax2.plot([datetime.datetime(2026, 1, 1, 0, 0), datetime.datetime(2026, 1, 4, 0, 0), datetime.datetime(2026, 1, 9, 0, 0)], [1, 2, 3])
ax2.yaxis.set_major_formatter(e)

if __name__ == "__main__":
    plt.show()
