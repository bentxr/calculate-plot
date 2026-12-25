# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
im = axs[0].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
fig.colorbar(im)
axs[1].plot([1, 3, 2], lw=6)
axs[1].set_title('tight')
fig.savefig('a.svg', bbox_inches='tight', pad_inches=0.3, dpi=120)

if __name__ == "__main__":
    plt.show()
