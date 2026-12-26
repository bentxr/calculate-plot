# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8, 7))
a = axs[0, 0].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['-', '/', '\\', '//'], cmap='gray')
a.set_edgecolor(['blue', 'grey', 'yellow', 'red'])
b = axs[0, 1].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['x', None, 'o'])
b.set_edgecolor(['r', 'g'])
b.set_linewidth([1, 3, 2])
b.set_linestyle(['--', '-', ':'])
b.set_alpha(0.6)
d = axs[1, 0].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['/', '.'], colors=['w', 'c', 'y'])
d.set_edgecolor('face')
d.set_linewidth(2)
e = axs[1, 1].contourf([[0, 1, 2], [1, 3, 4], [2, 4, 6]], hatches=['+', '*'])
e.set_edgecolor('none')
e.set_linestyle([(0, (3, 1)), '-'])

if __name__ == "__main__":
    plt.show()
