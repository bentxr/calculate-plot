# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt
import matplotlib.dates as mdates

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(3, 2, figsize=(9, 7))
a[0, 0].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
l = a[0, 0].xaxis.get_major_locator()
f = mdates.ConciseDateFormatter(l)
a[0, 0].xaxis.set_major_formatter(f)
a[0, 0].invert_xaxis()
o = mdates.MonthLocator([1, 6])
a[0, 1].xaxis.set_major_locator(o)
a[0, 1].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
a[1, 0].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
o = mdates.MonthLocator(interval=3)
a[1, 0].xaxis.set_major_locator(o)
a[1, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])
l = a[1, 1].xaxis.get_major_locator()
f = mdates.AutoDateFormatter(l, defaultfmt='%Y')
a[1, 1].xaxis.set_major_formatter(f)
a[2, 0].plot([1, 2, 3], [datetime.datetime(2020, 1, 1, 0, 0), datetime.datetime(2020, 2, 1, 0, 0), datetime.datetime(2020, 2, 15, 0, 0)])
d = mdates.DateFormatter('%d/%m')
a[2, 0].yaxis.set_major_formatter(d)
a[2, 1].plot([18262, 18300], [1, 2])
a[2, 1].xaxis.set_major_formatter(d)
g = a[2, 1].xaxis.get_major_formatter()
a[2, 1].set_xlim(18262, 18290)

if __name__ == "__main__":
    plt.show()
