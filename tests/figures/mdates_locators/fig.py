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

fig, a = plt.subplots(4, 2, figsize=(9, 8.8), layout='constrained')
a[0, 0].plot([datetime.datetime(2001, 3, 5, 10, 0), datetime.datetime(2019, 7, 1, 0, 0)], [1, 2])
o = mdates.YearLocator(5)
a[0, 0].xaxis.set_major_locator(o)
o = mdates.YearLocator()
a[0, 0].xaxis.set_minor_locator(o)
a[0, 1].plot([datetime.datetime(2001, 3, 5, 10, 0), datetime.datetime(2010, 7, 1, 0, 0)], [1, 2])
o = mdates.YearLocator(2, month=7, day=4)
a[0, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%Y-%m-%d')
a[0, 1].xaxis.set_major_formatter(o)
a[1, 0].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
o = mdates.MonthLocator()
a[1, 0].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%b\n%Y')
a[1, 0].xaxis.set_major_formatter(o)
o = mdates.MonthLocator(bymonthday=15)
a[1, 0].xaxis.set_minor_locator(o)
a[1, 1].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 6, 10, 0, 0)], [1, 2])
o = mdates.MonthLocator([1, 4, 7], bymonthday=-1)
a[1, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%d %B')
a[1, 1].xaxis.set_major_formatter(o)
a[2, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])
o = mdates.WeekdayLocator(0)
a[2, 0].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%a %-d')
a[2, 0].xaxis.set_major_formatter(o)
o = mdates.DayLocator()
a[2, 0].xaxis.set_minor_locator(o)
a[2, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 4, 20, 0, 0)], [1, 2])
o = mdates.WeekdayLocator(byweekday=(1, 4), interval=2)
a[2, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%j')
a[2, 1].xaxis.set_major_formatter(o)
a[3, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 4, 20, 0, 0)], [1, 2])
o = mdates.DayLocator([1, 15, -1])
a[3, 0].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%x')
a[3, 0].xaxis.set_major_formatter(o)
a[3, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])
o = mdates.DayLocator(interval=5)
a[3, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%m/%d')
a[3, 1].xaxis.set_major_formatter(o)

if __name__ == "__main__":
    plt.show()
