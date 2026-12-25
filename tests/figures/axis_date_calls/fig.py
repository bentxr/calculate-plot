# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(12, 6))
axs[0, 0].xaxis_date()
axs[0, 0].plot([14000, 14100, 14400], [1, 3, 2])
axs[0, 1].plot([1, 3, 2], [100.25, 100.5, 101])
axs[0, 1].yaxis_date(None)
axs[1, 0].xaxis_date()
axs[1, 1].set_xticks([0, 1])
axs[1, 1].xaxis_date()
axs[1, 1].plot([0, 1], [0, 1])
axs[0, 2].set_xticks([14610, 14612])
axs[0, 2].plot([datetime.datetime(2010, 1, 1, 0, 0), datetime.datetime(2010, 1, 5, 0, 0)], [1, 2])
axs[1, 2].xaxis_date()
axs[1, 2].set_xticks([14610, 14612])
axs[1, 2].plot([14610, 14613], [1, 2])

if __name__ == "__main__":
    plt.show()
