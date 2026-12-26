# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt
from matplotlib import offsetbox

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, ax = plt.subplots(figsize=(7, 6))
ax.plot([0, 1, 2], [0, 2, 1])
t_upper_right = offsetbox.AnchoredText('upper right', loc='upper right')
ax.add_artist(t_upper_right)
t_upper_left = offsetbox.AnchoredText('upper left', loc='upper left')
ax.add_artist(t_upper_left)
t_lower_left = offsetbox.AnchoredText('lower left', loc='lower left')
ax.add_artist(t_lower_left)
t_lower_right = offsetbox.AnchoredText('lower right', loc='lower right')
ax.add_artist(t_lower_right)
t_center_left = offsetbox.AnchoredText('center left', loc='center left')
ax.add_artist(t_center_left)
t_center_right = offsetbox.AnchoredText('center right', loc='center right')
ax.add_artist(t_center_right)
t_lower_center = offsetbox.AnchoredText('lower center', loc='lower center')
ax.add_artist(t_lower_center)
t_upper_center = offsetbox.AnchoredText('upper center', loc='upper center')
ax.add_artist(t_upper_center)
t_center = offsetbox.AnchoredText('center', loc='center')
ax.add_artist(t_center)
r = offsetbox.AnchoredText('two\nlines', 5, pad=0.1, borderpad=(3, 1), prop={'size': 14, 'color': 'r', 'ha': 'center'})
ax.add_artist(r)

if __name__ == "__main__":
    plt.show()
