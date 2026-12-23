# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'axes.ymargin': 0.3,
})
fig, ax = plt.subplots(figsize=(4.0, 3.0))
ax.set_xscale('symlog')
ax.contour([-4.933, -2.05, 0.719, 2.097], [-4.005, -2.961, -0.426], [[5, -3.852, 1, 3], [1.261, -1.831, -4, -2.474], [0.5, -2.9470364949126537, 0.135, -4.274]], [-1.5, 0.5, 3, 4])
ax.vlines([2.575, 4, -1, -4, 0.001], 0.5, 4)

if __name__ == "__main__":
    plt.show()
