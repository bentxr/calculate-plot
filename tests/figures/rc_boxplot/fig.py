# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'boxplot.boxprops.linestyle': '--',
    'boxplot.capprops.linewidth': 3.0,
    'boxplot.flierprops.linestyle': ':',
    'boxplot.flierprops.linewidth': 2.5,
    'boxplot.flierprops.markeredgewidth': 2.0,
    'boxplot.flierprops.markersize': 11,
    'boxplot.meanline': True,
    'boxplot.showmeans': True,
    'boxplot.meanprops.linewidth': 2.5,
    'boxplot.meanprops.linestyle': '-.',
    'boxplot.medianprops.linestyle': ':',
    'boxplot.medianprops.linewidth': 3.0,
    'boxplot.whiskerprops.linewidth': 2.0,
})
fig, a = plt.subplots(1, 2)
a[0].boxplot([[1, 2, 3, 3.5, 4, 12], [2, 3, 5, 6, 6.5, -4], [1, 4, 4.2, 5, 7, 9]])
a[1].boxplot([[1, 2, 3, 3.5, 4, 12], [2, 3, 5, 6, 6.5, -4], [1, 4, 4.2, 5, 7, 9]], vert=False)

if __name__ == "__main__":
    plt.show()
