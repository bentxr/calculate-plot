# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.text as mtext

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4))
a = mtext.Text(0.5, 0.5, 'in the middle', color='r', ha='center', va='center', fontsize=14, rotation=30)
axs[0].add_artist(a)
a.set_alpha(0.6)
b = mtext.Text(0.1, 0.9, 'two\nlines', transform=axs[1].transAxes, multialignment='right', linespacing=1.5, bbox={'boxstyle': 'round', 'facecolor': 'y'})
axs[1].add_artist(b)
c = mtext.Text()
c.set_text('later $x^2$')
c.set_position((0.9, 0.4))
axs[1].add_artist(c)
e = mtext.Text(x=0.8, y=0.7, text='free', clip_on=False, color=None, rotation=None, fontproperties={'weight': 'bold'})
axs[1].add_artist(e)
d = mtext.Text(0.5, 0.97, 'of the figure', ha='center', va='top', family='monospace')
fig.add_artist(d)

if __name__ == "__main__":
    plt.show()
