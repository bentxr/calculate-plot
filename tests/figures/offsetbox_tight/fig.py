# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(5, 4))
ax.set_title('tight')
a = offsetbox.AnchoredText('outside', 'upper left', bbox_to_anchor=(1.05, 1.0), bbox_transform=ax.transAxes)
ax.add_artist(a)
t = offsetbox.TextArea('far')
b = offsetbox.AnnotationBbox(t, (0.5, 0), xybox=(0.5, -0.4), xycoords='axes fraction', arrowprops={'arrowstyle': '->'})
ax.add_artist(b)
f = offsetbox.AnchoredText('of the figure', 'lower left', bbox_to_anchor=(0.0, 0.0), bbox_transform=fig.transFigure)
fig.add_artist(f)
fig.savefig('x.png', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
