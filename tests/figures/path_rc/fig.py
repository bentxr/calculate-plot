# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

ws = patheffects.withStroke(linewidth=5, foreground='c')
ts = patheffects.withTickedStroke(length=0.5)
plt.rcParams.update({'path.sketch': (2, 50, 4), 'path.effects': [ws]})
fig, axs = plt.subplots(1, 2, figsize=(9, 4))
axs[0].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6], 'o-')
axs[0].text(1, 5, 'text')
with plt.rc_context({'path.effects': [ts], 'path.sketch': None}):
    axs[1].plot([0, 1, 2, 3, 4, 5], [1, 3, 2, 5, 4, 6])
    axs[1].axhline(3)
axs[1].plot([0, 1, 2, 3, 4, 5], [2, 1, 4, 3, 6, 5])
plt.rcParams.update({'path.effects': []})
axs[1].text(1, 5, 'text')

if __name__ == "__main__":
    plt.show()
