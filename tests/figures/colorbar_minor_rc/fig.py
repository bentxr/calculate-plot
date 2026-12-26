# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

plt.rcParams.update({
    'xtick.minor.visible': True,
    'ytick.minor.visible': True,
})
fig, a = plt.subplots(2, 2)
i1 = a[0, 0].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b1 = fig.colorbar(i1, ax=a[0, 0])
i2 = a[0, 1].imshow([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b2 = fig.colorbar(i2, ax=a[0, 1], orientation='horizontal')
f = a[1, 0].contourf([[0, 1, 2, 3], [4, 5, 6, 7], [8, 9, 10, 12]])
b3 = fig.colorbar(f, ax=a[1, 0])
i4 = a[1, 1].imshow([[1, 10], [100, 1000]], norm='log')
b4 = fig.colorbar(i4, ax=a[1, 1])

if __name__ == "__main__":
    plt.show()
