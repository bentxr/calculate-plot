# Written by calculate-plot 0.1.0: this script draws the same figure with Matplotlib 3.11.2.
import locale

import matplotlib.pyplot as plt

# Text is shaped for the language of the locale: this is the one the figure was made with.
try:
    locale.setlocale(locale.LC_CTYPE, "C.UTF-8")
except locale.Error:
    locale.setlocale(locale.LC_CTYPE, "C")

fig, axs = plt.subplots(2, 2, figsize=(8.0, 6.0))
tw = axs[0, 0].twinx()
m = axs[0, 0].imshow([[0.5, 5, -0.6], [-5, -0.1, 3.8]], aspect='auto')
fig.colorbar(m)
axs[0, 1].contourf([[5, 1, -0.4], [0.0, 10.0, -1], [-2.6, 0.5, 5]])
p = plt.Polygon([[4.7, 5], [5, 5], [4.9, 3]])
axs[0, 1].add_patch(p)
axs[1, 0].axline((-0.33, 2.82), slope=0, label='flat')
axs[1, 0].pcolor([0.8, 4.432, 4.451], [-0.114, 0.558, 2.227], [[0.26, 0.001], [-4.39, -4]])
axs[1, 0].legend()
axs[1, 1].axline((0, 0), (1, 1), label='steep')
axs[1, 1].plot([0, 1, 2], [1, 3, 0])
axs[1, 1].legend()

if __name__ == "__main__":
    plt.show()
