# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 4.6))
axs[0, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 0].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 1].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[1, 2].plot([0, 1, 2, 3, 4, 5], [0.3, 2.2, 1.1, 4.7, 3.9, 6.4])
axs[0, 0].xaxis.set_ticks([1, 2, 4], ['one', 'two', 'four'], rotation=20)
axs[0, 0].yaxis.set_ticks([0, 3, 6])
axs[0, 0].yaxis.set_ticklabels(['a', 'b', 'c'], color='r')
axs[0, 0].yaxis.set_ticks([1.5, 4.5], minor=True)
axs[0, 1].xaxis.grid(True, color='r', linestyle=':')
axs[0, 1].yaxis.grid(which='major', visible=True)
axs[0, 1].yaxis.set_inverted(True)
axs[0, 2].xaxis.minorticks_on()
axs[0, 2].yaxis.set_visible(False)
axs[0, 2].xaxis.set_inverted(False)
axs[1, 0].xaxis.set(label_position='top', ticks_position='top', label_text='up')
axs[1, 0].minorticks_on()
axs[1, 0].yaxis.minorticks_off()
axs[1, 1].xaxis.set_zorder(5)
a = axs[1, 1].get_xticklabels()
axs[1, 1].spines.bottom.set_position(('outward', 6))
a[1].set_color('r')
b = axs[1, 2].get_xticklabels()
axs[1, 2].cla()
b[1].set_color('r')
axs[1, 2].plot([0.3, 2.2, 1.1, 4.7, 3.9, 6.4], [0, 1, 2, 3, 4, 5])

if __name__ == "__main__":
    plt.show()
