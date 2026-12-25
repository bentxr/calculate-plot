# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 3, figsize=(9, 3))
im = axs[0].imshow([[1, 2], [3, 4]])
axs[1].plot([1, 2, 5], [1, 3, 2])
axs[2].plot([1, 2, 5], [1, 3, 2])
plt.sca(axs[1])
fig.colorbar(im, ax=axs[0])
plt.delaxes()
plt.title('on the bar')

if __name__ == "__main__":
    plt.show()
