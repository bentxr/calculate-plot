# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 3, figsize=(9, 5))
a = axs[0, 0].plot([1, 3, 2])
b = axs[0, 0].bar([0, 1, 2], [1, 2, 1], color='0.8')
s = axs[0, 0].scatter([0, 1], [2, 3])
axs[0, 0].legend([s, a[0], b], ['points', 'line', 'bars'])
ls = axs[0, 1].plot([1, 2], [1, 2], [1, 2], [2, 1])
axs[0, 1].legend(['one', 'two'], loc='center')
m = axs[0, 2].plot([1, 2], [1, 2], [1, 2], [2, 1])
axs[0, 2].legend(handles=m, labels=['x', 'y'], bbox_to_anchor=(1, 1), loc='upper right')
f = axs[1, 0].plot([1, 2], label='first')
g = axs[1, 0].plot([2, 1], label='_hidden')
axs[1, 0].legend(handles=[g[0], f[0]], bbox_to_anchor=(0, 1.02, 1, 0.1), loc='lower left')
e = axs[1, 1].errorbar([1, 2], [1, 2], yerr=0.3)
st = axs[1, 1].stem([1, 2])
axs[1, 1].legend([e, st], ['e', 's'], loc='best')
fb = axs[1, 2].fill_between([0, 1], [1, 2])
axs[1, 2].plot([0, 1], [3, 1])
axs[1, 2].text(0.5, 1, 't')
axs[1, 2].legend(labels=['area', 'line', 'none'])
fl = fig.legend([a[0]], ['figure'], loc='lower center')
fl.set_title('all')

if __name__ == "__main__":
    plt.show()
