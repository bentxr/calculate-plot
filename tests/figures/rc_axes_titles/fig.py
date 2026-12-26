# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'axes.titlecolor': 'r',
    'axes.titlelocation': 'right',
    'xaxis.labellocation': 'left',
    'yaxis.labellocation': 'top',
    'axes.spines.left': False,
    'axes.spines.right': False,
    'axes.spines.bottom': False,
    'figure.subplot.hspace': 0.7,
    'figure.subplot.wspace': 0.6,
    'figure.subplot.right': 0.8,
})
fig, a = plt.subplots(2, 2)
a[0, 0].set_title('Title')
a[0, 0].set_xlabel('x')
a[0, 0].set_ylabel('y')
a[1, 1].plot([1, 3, 2])

if __name__ == "__main__":
    plt.show()
