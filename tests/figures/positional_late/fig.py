# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2)
axs[0, 0].plot([0, 1, 2, 3, 4], [1, 3, 2, 5, 4])
axs[0, 0].set_title('left', None, 'left', 12)
axs[0, 0].set_title('big', {'fontsize': 16})
axs[0, 0].set_xlabel('x', {'color': 'red'}, 10)
axs[0, 0].set_ylabel('y', None, 1)
axs[0, 0].grid(True, 'major', 'y')
axs[0, 1].fill_between([0, 1, 2, 3, 4], [1, 3, 2, 5, 4], [2, 2, 3, 3, 3], [True, True, True, False, True], True)
axs[0, 1].locator_params('x', True, nbins=3)
axs[0, 1].yaxis.grid(True, 'both')
axs[1, 0].fill_betweenx([0, 1, 2, 3, 4], [1, 3, 2, 5, 4], 0, None, 'mid')
axs[1, 0].xaxis.set_tick_params('major', True, labelsize=6)
axs[1, 0].fill_between([6, 7, 8], [1, 2, 1], 0, None, False, 'post')
axs[1, 1].broken_barh([[0, 1], [2, 1.5]], [1, 2], 'center')
plt.title('last', None, 'right')
plt.xlabel('px', None, 6)
plt.ylabel('py', None, 3)

if __name__ == "__main__":
    plt.show()
