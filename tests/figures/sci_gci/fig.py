# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(6, 3))
im = axs[0].imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
mesh = axs[1].pcolormesh([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.sci(mesh)
plt.spring()
plt.sca(axs[0])
other = plt.gci()
plt.colorbar(other)
plt.sci(im)
plt.clim(0, 3)
plt.gray()

if __name__ == "__main__":
    plt.show()
