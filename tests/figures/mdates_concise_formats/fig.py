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

fig, a = plt.subplots(4, 2, figsize=(9, 9), layout='constrained')
a[0, 0].plot([datetime.datetime(2001, 3, 5, 10, 0), datetime.datetime(2019, 7, 1, 0, 0)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[0, 0].xaxis.set_major_locator(l)
a[0, 0].xaxis.set_major_formatter(f)
a[0, 1].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[0, 1].xaxis.set_major_locator(l)
a[0, 1].xaxis.set_major_formatter(f)
a[1, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[1, 0].xaxis.set_major_locator(l)
a[1, 0].xaxis.set_major_formatter(f)
a[1, 1].plot([datetime.datetime(2020, 2, 27, 7, 30), datetime.datetime(2020, 3, 3, 0, 0)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[1, 1].xaxis.set_major_locator(l)
a[1, 1].xaxis.set_major_formatter(f)
a[2, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 2, 21, 19, 10)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[2, 0].xaxis.set_major_locator(l)
a[2, 0].xaxis.set_major_formatter(f)
a[2, 1].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 7, 40)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[2, 1].xaxis.set_major_locator(l)
a[2, 1].xaxis.set_major_formatter(f)
a[3, 0].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 7, 30, 42)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[3, 0].xaxis.set_major_locator(l)
a[3, 0].xaxis.set_major_formatter(f)
a[3, 1].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 7, 30, 10, 600000)], [1, 2])
l = mdates.AutoDateLocator()
f = mdates.ConciseDateFormatter(l, formats=['%y', '%b', '%d', '%H:%M', '%H:%M', '%S.%f'], zero_formats=['', '%y', '%b', '%b-%d', '%H:%M', '%H:%M'], offset_formats=['', '%Y', '%b %Y', '%d %b %Y', '%d %b %Y', '%d %b %Y %H:%M'])
a[3, 1].xaxis.set_major_locator(l)
a[3, 1].xaxis.set_major_formatter(f)

if __name__ == "__main__":
    plt.show()
