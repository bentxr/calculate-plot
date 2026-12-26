# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.ticker as mticker

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(10, 4.8))
axs[0, 0].loglog([1, 3, 40], [2, 9, 30])
axs[0, 1].loglog([1, 3, 40], [2, 9, 30])
axs[0, 2].loglog([0.5, 4000], [0.001, 10000000.0])
axs[1, 0].loglog([1, 3, 40], [2, 9, 30])
axs[1, 1].loglog([1, 3, 40], [2, 9, 30])
axs[1, 2].loglog([0.5, 4000], [0.001, 10000000.0])
a = mticker.LogFormatter()
axs[0, 0].xaxis.set_major_formatter(a)
a2 = mticker.LogFormatter(10, False, minor_thresholds=(3, 2))
axs[0, 0].xaxis.set_minor_formatter(a2)
b = mticker.LogFormatterExponent()
axs[0, 0].yaxis.set_major_formatter(b)
b2 = mticker.LogFormatterExponent(minor_thresholds=(2, 0.1))
axs[0, 0].yaxis.set_minor_formatter(b2)
d = mticker.LogFormatterMathtext()
axs[0, 1].xaxis.set_major_formatter(d)
d2 = mticker.LogFormatterMathtext(10, minor_thresholds=(float('inf'), 1))
axs[0, 1].xaxis.set_minor_formatter(d2)
e = mticker.LogFormatterSciNotation()
axs[0, 1].yaxis.set_major_formatter(e)
e2 = mticker.LogFormatterSciNotation(10, labelOnlyBase=True)
axs[0, 1].yaxis.set_minor_formatter(e2)
f = mticker.LogFormatter()
axs[0, 2].xaxis.set_major_formatter(f)
f2 = mticker.LogFormatterExponent()
axs[0, 2].yaxis.set_major_formatter(f2)
g = mticker.LogFormatterMathtext(base=2)
axs[1, 0].xaxis.set_major_formatter(g)
g2 = mticker.LogFormatter(2)
axs[1, 0].yaxis.set_major_formatter(g2)
axs[1, 1].plot([-300, 0, 500], [1, 2, 3])
axs[1, 1].set_xscale('symlog')
h = mticker.LogFormatter(linthresh=2)
axs[1, 1].xaxis.set_major_formatter(h)
k = mticker.LogFormatterSciNotation()
axs[1, 2].yaxis.set_major_formatter(k)
k.set_label_minor(True)
k.set_base(10)

if __name__ == "__main__":
    plt.show()
