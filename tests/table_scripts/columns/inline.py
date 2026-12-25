# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

when = np.array(['2026-01-01', '2026-01-02T12:30:00', '2026-01-04', '2026-01-08T01:02:03.25', '2026-01-09', '2026-01-11'], dtype='datetime64[ns]')
ra = np.array([1.5, 2.5, 3.5, 4.5, 5.5, 6.5], dtype=float)
n = np.array([1, 2, 0, 4, 5, 3], dtype=np.int64)
n_missing = np.isin(np.arange(6), [2])
odd_name = np.array([1, 2, 3, 4, 5, 6], dtype=np.int64)
ok = np.array([True, False, False, True, False, True], dtype=np.bool)

fig, ax = plt.subplots()
ax.plot(when, ra, 'o-')
ax.plot(when, np.where(n_missing, np.nan, n), 's-')
ax.scatter(when, odd_name)
ax.fill_between(when, ra, where=ok, alpha=0.2)

if __name__ == "__main__":
    plt.show()
