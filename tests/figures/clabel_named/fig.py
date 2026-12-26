# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots()
cs = ax.contour([[1, 2, 3, 4], [2, 3, 4, 5], [3, 4, 6, 7], [4, 6, 8, 9]])
labels = cs.clabel(inline=True, fontsize=9)
labels[0].set_color('r')
labels[-1].set_rotation(0)
more = ax.clabel(cs, [3], fontsize=20)
cs.labelTexts[1].set_bbox({'fc': 'w', 'ec': 'none', 'pad': 1})
more[-1].set_fontweight('bold')

if __name__ == "__main__":
    plt.show()
