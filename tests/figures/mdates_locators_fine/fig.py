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

fig, a = plt.subplots(3, 2, figsize=(9, 6.6000000000000005), layout='constrained')
a[0, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 2, 21, 19, 10)], [1, 2])
o = mdates.HourLocator([0, 6, 12, 18])
a[0, 0].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%H:%M')
a[0, 0].xaxis.set_major_formatter(o)
o = mdates.HourLocator()
a[0, 0].xaxis.set_minor_locator(o)
a[0, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 2, 20, 19, 10)], [1, 2])
o = mdates.HourLocator(interval=3)
a[0, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%I %p')
a[0, 1].xaxis.set_major_formatter(o)
a[1, 0].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 8, 10)], [1, 2])
o = mdates.MinuteLocator([0, 15, 30, 45])
a[1, 0].xaxis.set_major_locator(o)
o = mdates.MinuteLocator(interval=2)
a[1, 0].xaxis.set_minor_locator(o)
a[1, 1].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 7, 31, 20)], [1, 2])
o = mdates.SecondLocator(bysecond=[0, 20, 40])
a[1, 1].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%S s')
a[1, 1].xaxis.set_major_formatter(o)
o = mdates.SecondLocator(interval=5)
a[1, 1].xaxis.set_minor_locator(o)
a[2, 0].plot([datetime.datetime(2020, 2, 20, 7, 30, 10), datetime.datetime(2020, 2, 20, 7, 30, 10, 900)], [1, 2])
o = mdates.MicrosecondLocator(200)
a[2, 0].xaxis.set_major_locator(o)
o = mdates.DateFormatter('%f')
a[2, 0].xaxis.set_major_formatter(o)
a[2, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2023, 2, 20, 0, 0)], [1, 2])
o = mdates.AutoDateLocator(minticks=3, maxticks=5)
a[2, 1].xaxis.set_major_locator(o)

if __name__ == "__main__":
    plt.show()
