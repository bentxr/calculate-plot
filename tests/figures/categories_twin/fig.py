# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 3, figsize=(11, 3.5))
a[0].bar(['a', 'b', 'c'], [1, 2.5, 2])
t = a[0].twinx()
t.plot(['a', 'b', 'c'], [30, 20, 10], 'r-o')
a[1].plot([1, 2], [1, 2])
a[1].plot(['a', 'b', 'c'], [1, 2.5, 2])
a[1].set_xscale('log')
a[1].plot(['b', 'z'], [1, 2.5])
a[2].plot(['a', 'b', 'c'], [1, 2.5, 2])
a[2].cla()
a[2].plot(['c', 'a'], [1, 2])
a[2].xaxis.set_major_formatter('<{x}>')
a[2].minorticks_on()

if __name__ == "__main__":
    plt.show()
