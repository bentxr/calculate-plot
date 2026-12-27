# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
import matplotlib.lines as mlines
import matplotlib.text as mtext

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'savefig.bbox': 'tight',
})
fig, ax = plt.subplots()
t = mtext.Text(0.5, 0.97, 'a text of the figure')
fig.add_artist(t)
l = mlines.Line2D([0.02, 0.3], [0.01, 0.03], linewidth=4)
fig.add_artist(l)

if __name__ == "__main__":
    plt.show()
