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
b = offsetbox.AnchoredText('cut', 'lower left', bbox_to_anchor=(0.9, 0.9), bbox_transform=ax.transAxes)
ax.add_artist(b)
b.set_clip_on(True)
d = offsetbox.AnchoredText('away', 'lower left', bbox_to_anchor=(1.5, 0.9), bbox_transform=ax.transAxes)
ax.add_artist(d)
d.set_clip_on(True)
fig.savefig('x.png', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
