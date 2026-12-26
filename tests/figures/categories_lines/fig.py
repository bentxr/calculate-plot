# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(2, 3, figsize=(11, 6))
a[0, 0].plot(['a', 'b', 'c'], [1, 2.5, 2], 'o-')
a[0, 0].plot(['b', 'd', 'a'], [1, 2.5, 2])
a[0, 0].plot([0.5, 1.5], [1, 2], 'k--')
a[0, 1].scatter(['x', 'y', 'x'], ['high', 'low', 'mid'], c=[1, 2, 3])
a[0, 1].axvline('y')
a[0, 1].axhspan('low', 'mid', alpha=0.3)
a[0, 2].plot([1, 2.5, 2], ['1', '2', '10'])
a[0, 2].set_ylim('2', '10')
a[1, 0].step(['a', 'b', 'c'], [1, 2.5, 2])
a[1, 0].fill_between(['a', 'b', 'c'], [1, 2.5, 2], 0.5, alpha=0.3)
a[1, 0].set_xlim(left='a', right='c')
a[1, 1].vlines(['a', 'b', 'c'], 0, [1, 2.5, 2])
a[1, 1].hlines([0.5, 1], 'a', 'c')
a[1, 2].semilogy(['a', 'b', 'c'], [1, 2.5, 2])
a[1, 2].fill_between(['a', 'b', 'c'], [1, 1, 1], [1, 2.5, 2])

if __name__ == "__main__":
    plt.show()
