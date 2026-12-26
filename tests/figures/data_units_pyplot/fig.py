# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.subplot(2, 1, 1)
plt.plot('day', 'v', data={'day': np.array(['2026-01-01', '2026-01-11', '2026-01-21', '2026-02-01'], dtype='datetime64[D]'), 'v': [3, 1, 4, 2], 'kind': ['ant', 'bee', 'cat', 'dog']})
plt.legend()
plt.subplot(2, 1, 2)
plt.scatter('kind', 'v', data={'day': np.array(['2026-01-01', '2026-01-11', '2026-01-21', '2026-02-01'], dtype='datetime64[D]'), 'v': [3, 1, 4, 2], 'kind': ['ant', 'bee', 'cat', 'dog']})
plt.bar('kind', 'v', data={'day': np.array(['2026-01-01', '2026-01-11', '2026-01-21', '2026-02-01'], dtype='datetime64[D]'), 'v': [3, 1, 4, 2], 'kind': ['ant', 'bee', 'cat', 'dog']}, alpha=0.4)
plt.legend()

if __name__ == "__main__":
    plt.show()
