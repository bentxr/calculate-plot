# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import numpy as np

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(12, 3))
axs[0].errorbar(np.array(['2024-03-01T10:00:00', '2024-03-01T12:00:00'], dtype='datetime64[s]'), [1, 2], xerr=np.array([47, 94], dtype='timedelta64[m]'), fmt='o')
axs[1].errorbar(np.array(['2024-03-01T10:00:00', '2024-03-01T12:00:00'], dtype='datetime64[s]'), [1, 2], xerr=np.array([1900, 3800], dtype='timedelta64[s]'), fmt='o')
axs[2].errorbar(np.array(['2024-03-01T10:00:00', '2024-03-01T12:00:00'], dtype='datetime64[s]'), [1, 2], xerr=np.array([2500000, 5000000], dtype='timedelta64[ms]'), fmt='o')

if __name__ == "__main__":
    plt.show()
