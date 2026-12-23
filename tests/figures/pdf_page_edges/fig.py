# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(4.0, 3.0))
ax = fig.add_axes([0, 0, 1, 1])
ax.set_xlim(0, 1)
ax.set_ylim(0, 1)
ax.plot([0.5, 1.007, 0.5, -0.007, 0.5, 1.0], [0.5, 0.5, 1.007, 0.5, -0.007, 1.0], 'o')
ax.text(0.1, 0.8, 'กข ab')
ax.text(0.1, 0.6, 'été')
ax.text(0.1, 0.4, '𐌰x')

if __name__ == "__main__":
    plt.show()
