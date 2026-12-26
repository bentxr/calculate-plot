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
axs[0, 0].plot([0, 2000.0, 9000.0], [1e-09, 3e-07, 2e-06])
axs[0, 1].plot([1000000.0, 5000000.0, 30000000.0], [-4000.0, 0, 8000.0])
axs[0, 2].plot([1, 2, 3], [1, 2, 3])
axs[1, 0].plot([100001, 100002, 100003], [1, 2, 3])
axs[1, 1].plot([1000000.1, 1000000.2, 1000000.4], [1e+30, 2e+30, 9e+33])
axs[1, 2].plot([0, 1, 2], [5, 8, 11])
a = mticker.EngFormatter('Hz')
axs[0, 0].xaxis.set_major_formatter(a)
b = mticker.EngFormatter(unit='s', places=1, sep=' ')
axs[0, 0].yaxis.set_major_formatter(b)
d = mticker.EngFormatter(places=0)
axs[0, 1].xaxis.set_major_formatter(d)
e = mticker.EngFormatter('m', sep='')
axs[0, 1].yaxis.set_major_formatter(e)
f = mticker.EngFormatter()
axs[0, 2].xaxis.set_major_formatter(f)
g = mticker.EngFormatter('V', useMathText=True)
axs[0, 2].yaxis.set_major_formatter(g)
h = mticker.EngFormatter('Pa', useOffset=True)
axs[1, 0].xaxis.set_major_formatter(h)
k = mticker.EngFormatter('g', useOffset=True, useMathText=True)
axs[1, 1].xaxis.set_major_formatter(k)
l = mticker.EngFormatter()
axs[1, 1].yaxis.set_major_formatter(l)
p = mticker.EngFormatter('A', useOffset=5)
axs[1, 2].xaxis.set_major_formatter(p)

if __name__ == "__main__":
    plt.show()
