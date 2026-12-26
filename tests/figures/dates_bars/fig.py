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

fig, a = plt.subplots(2, 3, figsize=(13, 6))
a[0, 0].bar([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2], width=datetime.timedelta(seconds=36000), xerr=datetime.timedelta(seconds=7200), yerr=0.1)
a[0, 1].bar(np.array(['2024-03-01', '2024-03-02', '2024-03-04'], dtype='datetime64[D]'), [1, 2.5, 2], width=np.array([12, 24, 6], dtype='timedelta64[h]'))
a[0, 1].bar(np.array(['2024-03-06'], dtype='datetime64[D]'), [1], width=1, align='edge')
a[0, 2].barh(['a', 'b', 'c'], [datetime.timedelta(days=1), datetime.timedelta(days=2), datetime.timedelta(days=1, seconds=3600)], left=[datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)])
a[1, 0].barh([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2], height=0.5)
a[1, 1].bar([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 2.5, 2])
a[1, 1].stem([datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 3, 2, 0, 0), datetime.datetime(2024, 3, 4, 0, 0)], [1, 1, 1])
a[1, 2].broken_barh([(datetime.datetime(2024, 3, 1, 0, 0), datetime.timedelta(days=1)), (datetime.datetime(2024, 3, 4, 0, 0), datetime.timedelta(seconds=40000))], ('task', 0.5))
a[1, 2].broken_barh([(datetime.datetime(2024, 3, 2, 0, 0), datetime.timedelta(seconds=40000))], ('other', 0.5))

if __name__ == "__main__":
    plt.show()
