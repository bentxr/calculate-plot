# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(5, 4))
ax.plot([0, 1.3, 0.5], [0, 1.2, 0.5], 'o-', clip_on=False, markersize=20)
ax.set_xlim(0, 1)
ax.set_ylim(0, 1)
ax.table(cellText=[['a', 'b'], ['c', 'd']], rowLabels=['first row', 'second'], loc='bottom')
fig.tight_layout()

if __name__ == "__main__":
    plt.show()
