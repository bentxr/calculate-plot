# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(8, 4), layout='constrained')
a = axs[0].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['-', '/', '\\', '//'])
a.set_edgecolor(['blue', 'm'])
a.set_linestyle('--')
a.set_linewidth([1.5, 2.5])
b = axs[1].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['x', 'o'])
b.set_edgecolor(['k', 'r', 'g'])
b.set_hatchcolor('m')
fig.colorbar(b, ax=axs[1])

if __name__ == "__main__":
    plt.show()
