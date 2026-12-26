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
a[0].hist([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)])
a[1].hist(np.array(['2024-03-01', '2024-03-02', '2024-03-04'], dtype='datetime64[D]'), bins=[datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 12, 0), datetime.datetime(2024, 3, 5, 0, 0)])
a[2].hist([[datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0)]], range=(datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0)), bins=3)

if __name__ == "__main__":
    plt.show()
