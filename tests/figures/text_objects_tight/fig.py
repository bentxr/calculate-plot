# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.text as mtext

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig = plt.figure(figsize=(5, 4), layout='tight')
ax = fig.subplots()
ax.plot([1, 3, 2])
a = mtext.Text(2.2, 3, 'beyond the Axes', clip_on=False)
ax.add_artist(a)
b = mtext.Text(-0.5, 1, 'clipped', zorder=9)
ax.add_artist(b)

if __name__ == "__main__":
    plt.show()
