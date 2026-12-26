# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(7, 3))
cf = axs[0].contourf([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
cf.set_alpha(0.4)
fig.colorbar(cf)
cs = axs[0].contour([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]])
cs.clabel()
cs.set_alpha(0.5)
cs.set_clim(0, 5)
axs[1].plot([1, 2], label=3)
d = axs[1].contourf([[0, 1, 2, 3], [2, 4, 1, 0], [5, 3, 2, 6]], alpha=0.5)
fig.colorbar(d)
d.set_alpha(None)
d.set_edgecolor('k')
axs[1].legend()

if __name__ == "__main__":
    plt.show()
