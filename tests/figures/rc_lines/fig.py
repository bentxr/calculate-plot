# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'lines.antialiased': False,
    'lines.dash_capstyle': 'round',
    'lines.dash_joinstyle': 'bevel',
    'lines.linestyle': '--',
    'lines.marker': 's',
    'lines.markeredgecolor': 'k',
    'lines.markersize': 10,
    'lines.linewidth': 4.0,
    'patch.antialiased': False,
    'patch.linewidth': 3.0,
    'patch.force_edgecolor': True,
})
fig, a = plt.subplots(1, 1)
a.plot([1, 3, 1, 2])
a.bar([0, 1], [1, 0.5])
a.fill([1, 2, 3], [0, 1, 0])

if __name__ == "__main__":
    plt.show()
