# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
axs[0].plot([1, 3, 2], label='a line')
a = offsetbox.AnchoredText('upper left', loc='upper left')
axs[0].add_artist(a)
axs[0].legend()
axs[1].plot([3, 1, 2], label='another')
t = offsetbox.TextArea('a note')
b = offsetbox.AnnotationBbox(t, (1, 1), xybox=(20, 40), boxcoords='offset points', arrowprops={'arrowstyle': '->'})
axs[1].add_artist(b)
axs[1].table([['1', '2']], loc='bottom')
axs[1].legend()

if __name__ == "__main__":
    plt.show()
