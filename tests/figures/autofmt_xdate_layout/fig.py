# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 1, figsize=(5, 5), sharex=True, layout='constrained')
axs[0].plot([datetime.datetime(2024, 1, 1, 0, 0), datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 7, 1, 0, 0)], [1, 3, 2])
axs[1].plot([datetime.datetime(2024, 1, 1, 0, 0), datetime.datetime(2024, 3, 1, 0, 0), datetime.datetime(2024, 7, 1, 0, 0)], [1, 3, 2])
fig.autofmt_xdate(rotation=60)

if __name__ == "__main__":
    plt.show()
