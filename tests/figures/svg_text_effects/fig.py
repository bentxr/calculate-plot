# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import patheffects

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'svg.fonttype': 'none',
})
fig, a = plt.subplots(1, 1)
a.plot([1, 2, 3], label='line')
a.legend()
a.set_xlabel('words')
e = patheffects.withStroke(linewidth=3, foreground='yellow')
a.text(0.5, 2, 'outlined', path_effects=[e])
a.set_xticks([0, 1, 2], ['one', 'two', 'three'], rotation=45, ha='right')

if __name__ == "__main__":
    plt.show()
