# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import datetime
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'date.autoformatter.year': 'y%Y',
})
fig, a = plt.subplots(1, 1)
a.plot([datetime.datetime(2000, 1, 1, 0, 0), datetime.datetime(2020, 1, 1, 0, 0)], [1, 2])

if __name__ == "__main__":
    plt.show()
