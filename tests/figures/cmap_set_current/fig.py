# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(6, 5))
plt.sca(axs[0, 0])
plt.imshow([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.viridis()
plt.set_cmap('plasma')
plt.sca(axs[0, 1])
plt.pcolormesh([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.clim(1, 4)
plt.sca(axs[1, 0])
plt.scatter([1, 2, 3], [1, 3, 2], c=[1, 2, 3], label='s')
plt.legend()
plt.jet()
plt.clim([0, 5])
plt.sca(axs[1, 1])
plt.contourf([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
plt.cool()
plt.clim(vmin=-2)

if __name__ == "__main__":
    plt.show()
