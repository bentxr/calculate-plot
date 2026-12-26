# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3, figsize=(12, 6))
a[0, 0].plot(np.array(['2024-01-01', 'NaT', '2024-01-03', '2024-01-09'], dtype='datetime64[D]'), [1, 2, 3, 1])
a[0, 0].plot(np.array(['2024-01-04T12:00:01', '2024-01-05T00:00:00'], dtype='datetime64[s]'), [1, 3])
a[0, 1].scatter(np.array(['2024-01-01T00:00:00.123456789', '2024-01-01T00:00:00.123457789'], dtype='datetime64[ns]'), [1, 2])
a[0, 2].plot([1, 2], np.array(['1969-12-31T23', '1970-01-02T05'], dtype='datetime64[h]'))
a[1, 0].plot(np.array([1, 2, 5], dtype='timedelta64[D]'), [1, 2, 3])
a[1, 1].fill_between(np.array(['1950-01-01T00:00:00.5', '1960-06-01T10:20:30.123'], dtype='datetime64[ms]'), [1, 2])
a[1, 2].plot(np.array(['2024-01-01T10:20', '2024-01-01T11:45'], dtype='datetime64[m]'), [1, 2])
a[1, 2].axvline(datetime.datetime(2024, 1, 1, 11, 0))

if __name__ == "__main__":
    plt.show()
