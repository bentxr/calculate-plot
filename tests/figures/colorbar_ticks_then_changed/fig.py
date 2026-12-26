# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, a = plt.subplots(1, 4, figsize=(12, 3))
i0 = a[0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b0 = fig.colorbar(i0, ax=a[0])
b0.set_ticks([0, 5, 10], labels=['x', 'y', 'z'])
i0.set_clim(-2, 14)
i1 = a[1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b1 = fig.colorbar(i1, ax=a[1])
b1.minorticks_on()
i1.set_clim(-2, 14)
i2 = a[2].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=a[2])
b2.minorticks_on()
b2.minorticks_off()
i2.set_clim(-2, 14)
i3 = a[3].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(i3, ax=a[3])
b3.set_ticks([1, 3], minor=True)
b3.update_ticks()
i3.set_clim(-2, 14)

if __name__ == "__main__":
    plt.show()
