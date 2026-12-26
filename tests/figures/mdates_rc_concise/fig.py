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

plt.rcParams.update({
    'date.converter': 'concise',
})
fig, a = plt.subplots(2, 2, figsize=(8, 5))
a[0, 0].plot([datetime.datetime(2001, 3, 5, 10, 0), datetime.datetime(2019, 7, 1, 0, 0)], [1, 2])
a[0, 1].plot([datetime.datetime(2020, 1, 20, 0, 0), datetime.datetime(2021, 2, 10, 0, 0)], [1, 2])
a[1, 0].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])
o = mdates.DayLocator([1, 15])
a[1, 1].xaxis.set_major_locator(o)
a[1, 1].plot([datetime.datetime(2020, 2, 20, 7, 30), datetime.datetime(2020, 3, 20, 0, 0)], [1, 2])

if __name__ == "__main__":
    plt.show()
