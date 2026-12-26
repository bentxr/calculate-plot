# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 4, figsize=(12, 3))
a[0].hist(['b', 'a', 'b', 'c', 'b'])
a[1].hist([['a', 'b', 'a'], ['c', 'a']], stacked=True)
a[2].hist(['a', 'b', 'c', 'a'], bins=['a', 'b', 'c'], orientation='horizontal')
a[3].hist(['a', 'b', 'c', 'a', 'd'], bins=4, range=('a', 'c'), histtype='step')

if __name__ == "__main__":
    plt.show()
