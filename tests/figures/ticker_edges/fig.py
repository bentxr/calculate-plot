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
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
a = mticker.MultipleLocator(1.7)
axs[0, 0].xaxis.set_major_locator(a)
axs[0, 0].yaxis.set_major_locator(a)
b = mticker.PercentFormatter(7)
axs[0, 0].xaxis.set_major_formatter(b)
axs[0, 0].yaxis.set_major_formatter(b)
d = mticker.FixedLocator([1, 2, 4])
axs[0, 1].xaxis.set_major_locator(d)
axs[0, 1].xaxis.set_major_formatter('{x}|{pos}')
e = mticker.FixedLocator([1, 2.5])
axs[0, 1].yaxis.set_major_locator(e)
f = mticker.FormatStrFormatter('%s')
axs[0, 1].yaxis.set_major_formatter(f)
axs[0, 2].xaxis.set_major_formatter(lambda x, pos: f'{{{x:+.1f}}} \'a\' "b" \\ & μ')
n = mticker.NullLocator()
axs[0, 2].yaxis.set_minor_locator(n)
axs[0, 2].minorticks_on()
axs[1, 0].set_xscale('log')
g = axs[1, 0].xaxis.get_major_locator()
g.set_params(numticks=3, subs=[1, 3])
h = axs[1, 0].xaxis.get_minor_formatter()
h.set_label_minor(True)
axs[1, 1].set_yscale('log')
axs[1, 1].locator_params(axis='y', numticks=2)
axs[1, 2].boxplot([[1, 2, 3], [2, 3, 5]])
k = mticker.MultipleLocator(2)
axs[1, 2].yaxis.set_major_locator(k)
axs[1, 2].set_ylim(-1, 7)

if __name__ == "__main__":
    plt.show()
