# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(1, 2, figsize=(5.0, 3.0), dpi=120, layout='constrained')
im = axs[0].imshow([[0.0, 1.0, 2.0], [3.0, 5.0, 4.0]])
fig.colorbar(im, ax=axs[0], label='value $\\mu$')
cs = axs[1].contourf([[0.0, 1.0, 2.0], [3.0, 5.0, 4.0], [1.0, 1.5, 0.5]])
fig.colorbar(cs, ax=axs[1], orientation='horizontal')

if __name__ == "__main__":
    plt.show()
