# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'xtick.labelcolor': 'r',
    'xtick.minor.visible': True,
    'xtick.minor.bottom': False,
    'xtick.top': True,
    'ytick.left': False,
    'ytick.right': True,
    'ytick.major.right': False,
    'ytick.minor.visible': True,
    'ytick.minor.size': 8.0,
})
fig, a = plt.subplots(1, 2)
a[0].plot([1, 3, 2])

if __name__ == "__main__":
    plt.show()
