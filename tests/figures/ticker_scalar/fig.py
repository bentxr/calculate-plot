# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 4.6))
axs[0, 0].plot([100001, 100002, 100004], [10000000.0, 30000000.0, 50000000.0])
axs[0, 1].plot([1, 10, 1000], [1, 10, 1000])
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [3e-06, 2.2000000000000003e-05, 1.1000000000000001e-05, 4.7000000000000004e-05, 3.9e-05, 6.400000000000001e-05])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [300000.0, 2200000.0, 1100000.0, 4700000.0, 3900000.0, 6400000.0])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 2].plot([10, 20, 45], [20, 30, 95])
a = mticker.ScalarFormatter(useOffset=False)
axs[0, 0].xaxis.set_major_formatter(a)
b = mticker.ScalarFormatter(useMathText=True)
axs[0, 0].yaxis.set_major_formatter(b)
axs[0, 1].loglog([1, 10, 1000], [1, 10, 1000])
d = mticker.ScalarFormatter()
axs[0, 1].xaxis.set_major_formatter(d)
d2 = mticker.ScalarFormatter()
axs[0, 1].yaxis.set_major_formatter(d2)
d2.set_scientific(False)
e = mticker.ScalarFormatter()
e.set_powerlimits((-2, 2))
axs[0, 2].yaxis.set_major_formatter(e)
g = axs[1, 0].yaxis.get_major_formatter()
g.set_scientific(False)
h = mticker.ScalarFormatter()
h.set_useOffset(2.5)
axs[1, 1].xaxis.set_major_formatter(h)
axs[1, 1].yaxis.set_major_formatter(h)
axs[1, 2].set_xscale('log')
m = mticker.ScalarFormatter()
axs[1, 2].xaxis.set_major_formatter(m)
m2 = mticker.ScalarFormatter()
axs[1, 2].xaxis.set_minor_formatter(m2)
axs[1, 2].minorticks_on()
m3 = mticker.ScalarFormatter(True)
axs[1, 2].yaxis.set_minor_formatter(m3)
m3.set_useMathText(True)

if __name__ == "__main__":
    plt.show()
