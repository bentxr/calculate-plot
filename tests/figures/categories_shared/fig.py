# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 2, sharex=True, figsize=(8, 6))
a[0, 0].bar(['a', 'b', 'c'], [1, 2.5, 2])
a[1, 0].plot(['b', 'd'], [1, 2])
a[0, 1].scatter(['c', 'e'], [1, 2])
t = a[1, 1].twinx()
t.plot(['a', 'b', 'c', 'd', 'e'], [5, 4, 3, 2, 1], 'r')

if __name__ == "__main__":
    plt.show()
