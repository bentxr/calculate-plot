# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'path.snap': False,
    'axes.linewidth': 1.3,
})
fig, a = plt.subplots(1, 2)
a[0].bar([0, 1], [1, 0.53])
a[0].plot([0, 1, 1], [0.2, 0.2, 0.7], 's-')
a[0].legend(['a'])
a[1].pcolormesh([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], edgecolors='k')
a[1].text(1, 1, 't', bbox={})
a[1].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])

if __name__ == "__main__":
    plt.show()
