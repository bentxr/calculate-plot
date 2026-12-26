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

fig, a = plt.subplots(2, 4, figsize=(14, 6))
a[0, 0].pcolormesh([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2, 3], [[0, 1, 2], [3, 4, 5], [6, 7, 9]])
a[0, 1].contour([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2, 3], [[0, 1, 2], [3, 4, 5], [6, 7, 9]])
a[0, 2].imshow([[1, 2]], extent=(datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 4, 0, 0), 0, 1), aspect='auto')
a[0, 3].eventplot([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)])
a[1, 0].quiver([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2, 3], [1, 1, 1], [1, 0, 1])
a[1, 1].barbs(np.array(['2024-03-01', '2024-03-02', '2024-03-04'], dtype='datetime64[D]'), [1, 2, 3], [10, 20, 30], [1, 0, 1])
a[1, 2].stackplot([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2], [1, 2.5, 2])
a[1, 3].stairs([1, 2], [datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)])
a[1, 3].fill([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2])

if __name__ == "__main__":
    plt.show()
