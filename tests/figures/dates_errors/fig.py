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

fig, a = plt.subplots(1, 3, figsize=(12, 3.5))
a[0].errorbar([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2], xerr=datetime.timedelta(seconds=30000), yerr=0.2)
a[1].errorbar([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2], xerr=[datetime.timedelta(seconds=1000), datetime.timedelta(seconds=30000), datetime.timedelta(days=1)], capsize=3, fmt='o')
a[2].errorbar([1, 2.5, 2], [datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], yerr=[[datetime.timedelta(seconds=1000), datetime.timedelta(seconds=30000), datetime.timedelta(days=1)], [datetime.timedelta(days=1), datetime.timedelta(0), datetime.timedelta(seconds=7, microseconds=5)]], fmt='o')
a[2].errorbar([4, 5, 6], np.array(['2024-03-01', '2024-03-02', '2024-03-04'], dtype='datetime64[D]'), yerr=np.array([3, 6, 9], dtype='timedelta64[h]'))
a[2].errorbar([13, 14, 15], np.array(['2024-03-01', '2024-03-02', '2024-03-04'], dtype='datetime64[D]'), yerr=np.array([[3, 6, 9], [1, 2, 3]], dtype='timedelta64[h]'))

if __name__ == "__main__":
    plt.show()
