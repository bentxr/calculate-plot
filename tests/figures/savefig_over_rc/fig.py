# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'savefig.dpi': 50,
    'savefig.facecolor': 'y',
    'savefig.transparent': True,
    'savefig.bbox': 'tight',
    'savefig.pad_inches': 0.5,
})
fig, axs = plt.subplots(1, 1, figsize=(4, 3))
axs.plot([1, 2, 5], [1, 3, 2])
axs.set_title('a title')
axs.set_ylabel('y')
fig.savefig('figure.png', dpi='figure', transparent=False, pad_inches=None, facecolor=None, edgecolor='auto')

if __name__ == "__main__":
    plt.show()
