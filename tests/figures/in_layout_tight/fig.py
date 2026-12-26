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
ax.plot([0, 1], [0, 1], label='a')
t = ax.text(1.3, 0.5, 'not counted')
t.set_in_layout(False)
g = ax.legend(loc='upper left', bbox_to_anchor=(1.4, 1.0))
g.set_in_layout(False)
u = fig.text(0.0, -0.3, 'nor this')
u.set_in_layout(False)
h = fig.legend(loc='upper left', bbox_to_anchor=(0.0, 1.5))
h.set_in_layout(False)
b = offsetbox.AnchoredText('nor the box', 'upper left', bbox_to_anchor=(1.1, 1.0), bbox_transform=ax.transAxes)
ax.add_artist(b)
b.set_in_layout(False)
v = ax.set_title('title')
fig.savefig('x.png', bbox_inches='tight')

if __name__ == "__main__":
    plt.show()
