# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
d, caps, bars = axs[0].errorbar([1, 2, 3], [1, 2, 1], yerr=0.4, xerr=0.1, capsize=4)
d.set_marker('o')
caps[0].set_markeredgewidth(3)
plt.setp(bars, color='r', linewidth=3)
plt.setp(caps, 'color', 'g')
e = axs[0].errorbar([1, 2, 3], [3, 2, 3], yerr=0.2, label='e')
e[0].set_linestyle('--')
e.set_label('renamed')
axs[0].legend()
s = axs[1].stem([1, 3, 2])
s.markerline.set_markerfacecolor('none')
s.stemlines.set_linewidth(4)
s.baseline.set_color('k')
plt.setp(s.baseline, 'linestyle', ':')
ma, st, ba = axs[1].stem([2, 1, 3])
st.set_color('m')
ba.set_visible(False)

if __name__ == "__main__":
    plt.show()
